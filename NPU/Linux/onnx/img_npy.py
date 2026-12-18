import os
import numpy as np
from PIL import Image
from torchvision import transforms

input_shape = [1, 3, 640, 640]
NPY_FOLDER = "img_npy"
IMAGE_FOLDER = "image"
os.makedirs(NPY_FOLDER, exist_ok=True)

filenames = os.listdir(IMAGE_FOLDER)[0:50]
filenames.sort()
for filename in filenames:
    input_picture = os.path.join(IMAGE_FOLDER, filename)
    preprocess = transforms.Compose([
        transforms.Resize(input_shape[2]),
        transforms.CenterCrop(input_shape[2]),
        transforms.ToTensor(),
    ])
    image = Image.open(input_picture).convert("RGB")
    input_tensor = preprocess(image)
    img_show = input_tensor.permute(1, 2, 0).cpu().numpy() # (640,640,3)
    input_batch = input_tensor.unsqueeze(0)
    input_batch = input_batch.numpy().astype(np.float32)
    #input_batch = input_batch.numpy().astype(np.int8)
    np.save(NPY_FOLDER + "/" + filename.replace(".jpg", ".npy"), input_batch)
