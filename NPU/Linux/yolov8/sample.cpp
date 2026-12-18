/*
 * Copyright (C) 2021 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "neuron/api/RuntimeV2.h"

#include <cassert>
#include <iostream>
#include <vector>
#include <sstream>
#include <algorithm>
#include <dlfcn.h>
#include <chrono> 
#include <string>
#include <cstdint>
#include <cstdio>
#include <cmath>

#include <opencv2/opencv.hpp>

// typedef to the functions pointer signatures.
typedef
int (*FnNeuronRuntimeV2_create)(const char* pathToDlaFile, size_t nbThreads, void** runtime,
                                size_t backlog);

typedef
int (*FnNeuronRuntimeV2_getInputSize)(void* runtime, uint64_t handle, size_t* size);

typedef
int (*FnNeuronRuntimeV2_getOutputSize)(void* runtime, uint64_t handle, size_t* size);

typedef
int (*FnNeuronRuntimeV2_run)(void* runtime, SyncInferenceRequest req);

typedef
void (*FnNeuronRuntimeV2_release)(void* runtime);

typedef
int (*FnNeuronRuntimeV2_getOutputNumber)(void* runtime, size_t* size);

static FnNeuronRuntimeV2_create fnNeuronRuntimeV2_create;
static FnNeuronRuntimeV2_getInputSize fnNeuronRuntimeV2_getInputSize;
static FnNeuronRuntimeV2_getOutputSize fnNeuronRuntimeV2_getOutputSize;
static FnNeuronRuntimeV2_run fnNeuronRuntimeV2_run;
static FnNeuronRuntimeV2_release fnNeuronRuntimeV2_release;

static FnNeuronRuntimeV2_getOutputNumber fnNeuronRuntimeV2_getOutputNumber;

static int preprocess_image_to_chw_f32(const std::string& image_path,
                                       char* dst,
                                       size_t dst_size,
                                       int input_w = 640,
                                       int input_h = 640) {
    cv::Mat image_bgr = cv::imread(image_path, cv::IMREAD_COLOR);
    if (image_bgr.empty()) {
        std::cerr << "Cannot open image: " << image_path << std::endl;
        return -1;
    }

    cv::Mat image_rgb;
    cv::cvtColor(image_bgr, image_rgb, cv::COLOR_BGR2RGB);
    cv::resize(image_rgb, image_rgb, cv::Size(input_w, input_h));

    cv::Mat image_f32;
    image_rgb.convertTo(image_f32, CV_32FC3, 1.0f / 255.0f);

    const size_t tensor_size = static_cast<size_t>(3) * input_h * input_w * sizeof(float);
    if (tensor_size > dst_size) {
        std::cerr << "Input tensor bytes(" << tensor_size
                  << ") is larger than runtime required size(" << dst_size << ")"
                  << std::endl;
        return -1;
    }

    std::vector<cv::Mat> channels;
    cv::split(image_f32, channels);
    if (channels.size() != 3) {
        std::cerr << "Unexpected channel number: " << channels.size() << std::endl;
        return -1;
    }

    std::memset(dst, 0, dst_size);
    float* out = reinterpret_cast<float*>(dst);
    const size_t plane_size = static_cast<size_t>(input_h) * input_w;
    for (int c = 0; c < 3; ++c) {
        cv::Mat plane = channels[c].isContinuous() ? channels[c] : channels[c].clone();
        std::memcpy(out + c * plane_size, plane.ptr<float>(), plane_size * sizeof(float));
    }
    return 0;
}

struct DetBox {
    float x1;
    float y1;
    float x2;
    float y2;
    float score;
    int class_id;
};

static const char* const kCocoNames[] = {
    "person", "bicycle", "car", "motorcycle", "airplane", "bus", "train", "truck", "boat",
    "traffic_light", "fire_hydrant", "stop_sign", "parking_meter", "bench", "bird", "cat",
    "dog", "horse", "sheep", "cow", "elephant", "bear", "zebra", "giraffe", "backpack",
    "umbrella", "handbag", "tie", "suitcase", "frisbee", "skis", "snowboard", "sports_ball",
    "kite", "baseball_bat", "baseball_glove", "skateboard", "surfboard", "tennis_racket",
    "bottle", "wine_glass", "cup", "fork", "knife", "spoon", "bowl", "banana", "apple",
    "sandwich", "orange", "broccoli", "carrot", "hot_dog", "pizza", "donut", "cake", "chair",
    "couch", "potted_plant", "bed", "dining_table", "toilet", "tv", "laptop", "mouse",
    "remote", "keyboard", "cell_phone", "microwave", "oven", "toaster", "sink", "refrigerator",
    "book", "clock", "vase", "scissors", "teddy_bear", "hair_drier", "toothbrush"
};

static void draw_detection_labels(std::vector<uint8_t>& rgb, int width, int height,
                                  const std::vector<DetBox>& boxes) {
    const size_t expected_size =
        static_cast<size_t>(width) * static_cast<size_t>(height) * 3;
    if (rgb.size() != expected_size) {
        return;
    }

    cv::Mat rgb_mat(height, width, CV_8UC3, rgb.data());
    constexpr double kFontScale = 0.5;
    constexpr int kThickness = 1;

    for (const auto& b : boxes) {
        const int class_id = b.class_id;
        const char* class_name =
            (class_id >= 0 && class_id < 80) ? kCocoNames[class_id] : "unknown";
        char label[64];
        std::snprintf(label, sizeof(label), "%s %.2f", class_name, b.score);

        const int tx = std::max(0, std::min(static_cast<int>(std::lround(b.x1)), width - 1));
        const int ty = std::max(0, std::min(static_cast<int>(std::lround(b.y1)), height - 1));

        int baseline = 0;
        const cv::Size text_size =
            cv::getTextSize(label, cv::FONT_HERSHEY_SIMPLEX, kFontScale, kThickness, &baseline);

        // 标签默认绘制在检测框左上角上方；若上方空间不足则绘制到框内顶部
        int text_origin_y = ty - 4;
        if (text_origin_y - text_size.height < 0) {
            text_origin_y = std::min(height - 1, ty + text_size.height + 4);
        }

        const int bg_x1 = tx;
        const int bg_y1 = std::max(0, text_origin_y - text_size.height - 2);
        const int bg_x2 = std::min(width - 1, tx + text_size.width + 4);
        const int bg_y2 = std::min(height - 1, text_origin_y + baseline);

        cv::rectangle(rgb_mat, cv::Point(bg_x1, bg_y1), cv::Point(bg_x2, bg_y2),
                      cv::Scalar(0, 0, 0), cv::FILLED);
        cv::putText(rgb_mat, label, cv::Point(tx + 2, text_origin_y),
                    cv::FONT_HERSHEY_SIMPLEX, kFontScale,
                    cv::Scalar(0, 255, 0), kThickness, cv::LINE_AA);
    }
}

static float iou(const DetBox& a, const DetBox& b) {
    const float xx1 = std::max(a.x1, b.x1);
    const float yy1 = std::max(a.y1, b.y1);
    const float xx2 = std::min(a.x2, b.x2);
    const float yy2 = std::min(a.y2, b.y2);

    const float w = std::max(0.0f, xx2 - xx1);
    const float h = std::max(0.0f, yy2 - yy1);
    const float inter = w * h;
    const float area_a = std::max(0.0f, a.x2 - a.x1) * std::max(0.0f, a.y2 - a.y1);
    const float area_b = std::max(0.0f, b.x2 - b.x1) * std::max(0.0f, b.y2 - b.y1);
    const float uni = area_a + area_b - inter;
    return uni > 1e-6f ? (inter / uni) : 0.0f;
}

static std::vector<DetBox> nms(std::vector<DetBox> boxes, float iou_threshold) {
    std::sort(boxes.begin(), boxes.end(),
              [](const DetBox& a, const DetBox& b) { return a.score > b.score; });

    std::vector<DetBox> kept;
    std::vector<bool> removed(boxes.size(), false);
    for (size_t i = 0; i < boxes.size(); ++i) {
        if (removed[i]) {
            continue;
        }
        kept.push_back(boxes[i]);
        for (size_t j = i + 1; j < boxes.size(); ++j) {
            if (!removed[j] && iou(boxes[i], boxes[j]) > iou_threshold) {
                removed[j] = true;
            }
        }
    }
    return kept;
}

static std::vector<uint8_t> chw_f32_to_rgb_u8(const char* input, size_t input_len,
                                               int width, int height) {
    std::vector<uint8_t> rgb(static_cast<size_t>(width) * static_cast<size_t>(height) * 3, 0);
    const size_t required = static_cast<size_t>(3) * width * height * sizeof(float);
    if (input == nullptr || input_len < required) {
        return rgb;
    }

    const float* in = reinterpret_cast<const float*>(input);
    const size_t c_stride = static_cast<size_t>(width) * height;
    const float* r = in + 0 * c_stride;
    const float* g = in + 1 * c_stride;
    const float* b = in + 2 * c_stride;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const size_t idx = static_cast<size_t>(y) * width + x;
            const size_t out = idx * 3;
            rgb[out + 0] = static_cast<uint8_t>(std::min(255.0f, std::max(0.0f, r[idx] * 255.0f)));
            rgb[out + 1] = static_cast<uint8_t>(std::min(255.0f, std::max(0.0f, g[idx] * 255.0f)));
            rgb[out + 2] = static_cast<uint8_t>(std::min(255.0f, std::max(0.0f, b[idx] * 255.0f)));
        }
    }
    return rgb;
}

static void draw_rect(std::vector<uint8_t>& rgb, int width, int height,
                      int x1, int y1, int x2, int y2,
                      uint8_t cr = 0, uint8_t cg = 255, uint8_t cb = 0) {
    x1 = std::max(0, std::min(x1, width - 1));
    y1 = std::max(0, std::min(y1, height - 1));
    x2 = std::max(0, std::min(x2, width - 1));
    y2 = std::max(0, std::min(y2, height - 1));
    if (x2 < x1 || y2 < y1) {
        return;
    }

    const int thickness = 2;
    for (int t = 0; t < thickness; ++t) {
        int ty1 = std::max(0, y1 + t);
        int ty2 = std::min(height - 1, y2 - t);
        for (int x = x1; x <= x2; ++x) {
            size_t p1 = (static_cast<size_t>(ty1) * width + x) * 3;
            size_t p2 = (static_cast<size_t>(ty2) * width + x) * 3;
            rgb[p1 + 0] = cr; rgb[p1 + 1] = cg; rgb[p1 + 2] = cb;
            rgb[p2 + 0] = cr; rgb[p2 + 1] = cg; rgb[p2 + 2] = cb;
        }

        int tx1 = std::max(0, x1 + t);
        int tx2 = std::min(width - 1, x2 - t);
        for (int y = y1; y <= y2; ++y) {
            size_t p1 = (static_cast<size_t>(y) * width + tx1) * 3;
            size_t p2 = (static_cast<size_t>(y) * width + tx2) * 3;
            rgb[p1 + 0] = cr; rgb[p1 + 1] = cg; rgb[p1 + 2] = cb;
            rgb[p2 + 0] = cr; rgb[p2 + 1] = cg; rgb[p2 + 2] = cb;
        }
    }
}

static bool save_jpg(const std::string& path, const std::vector<uint8_t>& rgb,
                     int width, int height) {
    const size_t expected_size =
        static_cast<size_t>(width) * static_cast<size_t>(height) * 3;
    if (rgb.size() != expected_size) {
        return false;
    }

    cv::Mat rgb_mat(height, width, CV_8UC3,
                    const_cast<uint8_t*>(rgb.data()));
    cv::Mat bgr_mat;
    cv::cvtColor(rgb_mat, bgr_mat, cv::COLOR_RGB2BGR);

    const std::vector<int> jpeg_params = {cv::IMWRITE_JPEG_QUALITY, 95};
    return cv::imwrite(path, bgr_mat, jpeg_params);
}

void * load_func(void * handle, const char * func_name) {
    /* Load the function specified by func_name, and exit if the loading is failed. */
    void * func_ptr = dlsym(handle, func_name);

    if (func_ptr == nullptr) {
        std::cerr << "Find " << func_name << " function failed." << std::endl;
        exit(2);
    }
    return func_ptr;
}

int main(int argc, char * argv[]) {

    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " model.dla input.jpg" << std::endl;
        exit(1);
    }

    // Open the share library
    void* handle = dlopen("libneuronusdk_runtime.mtk.so", RTLD_LAZY);
    if (handle == nullptr) {
        std::cerr << "Failed to open libneuronusdk_runtime.mtk.so." << std::endl;
        if (auto err = dlerror()) {
            std::cerr << "Error: " << err << std::endl;
        } else {
            std::cerr << "Error: unknown error." << std::endl;
        }
        exit(1);
    }

    // Declare function pointer to each functions,
    // and load the function address into function pointer
#define LOAD(name) fn##name = reinterpret_cast<Fn##name>(load_func(handle, #name))
    LOAD(NeuronRuntimeV2_create);
    LOAD(NeuronRuntimeV2_getInputSize);
    LOAD(NeuronRuntimeV2_getOutputSize);
    LOAD(NeuronRuntimeV2_run);
    LOAD(NeuronRuntimeV2_release);
    LOAD(NeuronRuntimeV2_getOutputNumber);
#undef LOAD_FUNCTIONS

    // Step 1. Create neuron runtime environment
    void* runtime;
    int err_code = (*fnNeuronRuntimeV2_create)(argv[1], 1, &runtime, /* backlog */2048u);
    if (err_code != NEURONRUNTIME_NO_ERROR) {
        std::cerr << "Failed to create Neuron runtime." << std::endl;
        exit(3);
    }

    // Step 2. Get the required input buffer size (assuming there is only one input.)
    size_t required_input_size;
    err_code = (*fnNeuronRuntimeV2_getInputSize)(runtime, 0, &required_input_size);
    if (err_code != NEURONRUNTIME_NO_ERROR) {
        std::cerr << "Failed to get single input size for network." << std::endl;
        exit(3);
    }
    std::cout << "The required size of the input buffer is " << required_input_size << std::endl;

    // Preprocess benchmark: average by decoding jpg + preprocessing multiple times.
    double preprocess_total_ms = 0.0;
    std::vector<char> input_buffer(required_input_size, 0);

    auto t_pre_start = std::chrono::high_resolution_clock::now();
    if (preprocess_image_to_chw_f32(argv[2], input_buffer.data(), required_input_size) != 0) {
        std::cerr << "Failed to preprocess image." << std::endl;
        exit(1);
    }
    auto t_pre_end = std::chrono::high_resolution_clock::now();
    preprocess_total_ms +=
        std::chrono::duration<double, std::milli>(t_pre_end - t_pre_start).count();

    printf("Preprocess time(avg %d runs): %.2f ms\n", preprocess_total_ms);

    char* buf = input_buffer.data();

    // Step 3. Prepare the input buffer descriptor
    std::vector<IOBuffer> inputs;
    inputs.emplace_back(buf, required_input_size, -1);  // The first input

    // Step 4. Get the required output buffer size (assuming there is only one output.)
    size_t required_output_size, output_num;

	// Step 6. Get the number of outputs
	err_code = (*fnNeuronRuntimeV2_getOutputNumber)(runtime, &output_num);
	if (err_code != NEURONRUNTIME_NO_ERROR) {
		std::cerr << "Failed to get output number for network." << std::endl;
		exit(EXIT_FAILURE);
	}

    // Step 5. Prepare the output buffer descriptor
    std::vector<IOBuffer> outputs;

	// std::vector<BufferInfo> out_data;
	for (auto idx = 0u; idx < output_num; ++idx) {
		size_t required_size;

		// Step 7. Check the required output buffer size
		err_code = (*fnNeuronRuntimeV2_getOutputSize)(runtime, idx, &required_size);
		if (err_code != NEURONRUNTIME_NO_ERROR) {
			std::cerr << "Failed to get single output size for network." << std::endl;
			exit(EXIT_FAILURE);
		}

        size_t required_output_size;
        err_code = (*fnNeuronRuntimeV2_getOutputSize)(runtime, idx, &required_output_size);
        if (err_code != NEURONRUNTIME_NO_ERROR) {
            std::cerr << "Failed to get single output size for network." << std::endl;
            exit(3);
        }
        std::cout << "The required size of the output buffer is " << required_output_size << std::endl;
        unsigned char * out_buf = new unsigned char[required_output_size];
		outputs.emplace_back(out_buf, required_output_size, -1);

	}
    // Step 6. Do the inference with Neuron Runtime
    SyncInferenceRequest req { inputs.data(), outputs.data() };

    auto t_image_start = std::chrono::high_resolution_clock::now();

    err_code = (*fnNeuronRuntimeV2_run)(runtime, req);

    auto t_image_end = std::chrono::high_resolution_clock::now();
    double image_infer_ms = std::chrono::duration<double, std::milli>(t_image_end - t_image_start).count();
    printf("Inference time: %.2f ms\n", image_infer_ms);

    if (err_code != NEURONRUNTIME_NO_ERROR) {
        std::cerr << "Failed to inference." << std::endl;
        exit(3);
    }

    auto t_post_start = std::chrono::high_resolution_clock::now();

    // 1. 检查 outputs 不为空
    if (outputs.empty()) {
        std::cerr << "No outputs!" << std::endl;
        exit(1);
    }

    // 2. 后处理：解析 YOLO 输出并绘制框到 640x640 输入图（JPG）
    constexpr int kInW = 640;
    constexpr int kInH = 640;
    constexpr int kCols = 84;  // [x,y,w,h] + 80 classes
    constexpr float kScoreThreshold = 0.25f;
    constexpr float kNmsThreshold = 0.45f;

    if (outputs[0].buffer != nullptr && outputs[0].length >= sizeof(float) * kCols) {
        const float* out_ptr = reinterpret_cast<const float*>(outputs[0].buffer);
        const size_t total_float = outputs[0].length / sizeof(float);
        if (total_float % kCols == 0) {
            const size_t rows = total_float / kCols;  // N
            std::vector<DetBox> boxes;
            boxes.reserve(rows);

            for (size_t i = 0; i < rows; ++i) {
                const float x = out_ptr[0 * rows + i];
                const float y = out_ptr[1 * rows + i];
                const float w = out_ptr[2 * rows + i];
                const float h = out_ptr[3 * rows + i];

                int best_c = 0;
                float best_s = out_ptr[4 * rows + i];
                for (int c = 1; c < 80; ++c) {
                    const float s = out_ptr[(4 + c) * rows + i];
                    if (s > best_s) {
                        best_s = s;
                        best_c = c;
                    }
                }

                if (best_s < kScoreThreshold) {
                    continue;
                }

                float x1 = x - w * 0.5f;
                float y1 = y - h * 0.5f;
                float x2 = x + w * 0.5f;
                float y2 = y + h * 0.5f;

                x1 = std::max(0.0f, std::min(x1, static_cast<float>(kInW - 1)));
                y1 = std::max(0.0f, std::min(y1, static_cast<float>(kInH - 1)));
                x2 = std::max(0.0f, std::min(x2, static_cast<float>(kInW - 1)));
                y2 = std::max(0.0f, std::min(y2, static_cast<float>(kInH - 1)));

                boxes.push_back({x1, y1, x2, y2, best_s, best_c});
            }

            std::vector<DetBox> kept = nms(boxes, kNmsThreshold);
            std::vector<uint8_t> rgb = chw_f32_to_rgb_u8(buf, required_input_size, kInW, kInH);
            for (const auto& b : kept) {
                draw_rect(rgb, kInW, kInH,
                            static_cast<int>(std::round(b.x1)),
                            static_cast<int>(std::round(b.y1)),
                            static_cast<int>(std::round(b.x2)),
                            static_cast<int>(std::round(b.y2)));
            }
            draw_detection_labels(rgb, kInW, kInH, kept);

            const std::string vis_file = "output_with_boxes.jpg";
            if (save_jpg(vis_file, rgb, kInW, kInH)) {
                std::cout << "Saved boxed image: " << vis_file
                            << " (detections=" << kept.size() << ")" << std::endl;
            } else {
                std::cerr << "Failed to save boxed image." << std::endl;
            }
            
        }
    }

    // 3. 简单后处理：统计第一个输出 tensor 的最大值（按 float 解析）
    if (outputs[0].buffer != nullptr && outputs[0].length >= sizeof(float)) {
        size_t elem_count = outputs[0].length / sizeof(float);
        const float* out_ptr = reinterpret_cast<const float*>(outputs[0].buffer);
        float max_val = out_ptr[0];
        size_t max_idx = 0;
        for (size_t i = 1; i < elem_count; ++i) {
            if (out_ptr[i] > max_val) {
                max_val = out_ptr[i];
                max_idx = i;
            }
        }
        std::cout << "Postprocess summary: output[0] max value = " << max_val
                  << ", index = " << max_idx << std::endl;
    }

    auto t_post_end = std::chrono::high_resolution_clock::now();
    double postprocess_ms =
        std::chrono::duration<double, std::milli>(t_post_end - t_post_start).count();
        printf("Postprocess time(avg %d runs): %.2f ms\n", postprocess_ms);

    // Step 7. Release the runtime resource
    (*fnNeuronRuntimeV2_release)(runtime);

    // 4. 释放输出 buffer
    for (auto& out : outputs) {
        delete[] reinterpret_cast<unsigned char*>(out.buffer);
        out.buffer = nullptr;
    }

    // Close the share library
    if (dlclose(handle)) {
        std::cerr << "Failed to close libneuron_runtime.so." << std::endl;
        exit(1);
    }
    printf("Inference successfully!\n");

    return EXIT_SUCCESS;
}
