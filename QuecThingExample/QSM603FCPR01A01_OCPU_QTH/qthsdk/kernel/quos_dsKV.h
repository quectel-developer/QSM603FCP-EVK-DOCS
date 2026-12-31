/*************************************************************************
 * @version : 0.0.1
 * @date : 2023.03.03
 * @brief : the implements of dataStore
 * @copyright : Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 *************************************************************************/

#ifndef __QUOS_DSKV_H__
#define __QUOS_DSKV_H__
#include "qhal_types.h"
#include "qhal_mutex.h"
#include "qhal_errorCode.h"
#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct
    {
        quint8_t id;         /* Configuration item ID */
        qbool isString : 1;  /* Whether the configuration item is of string type */
        quint16_t size : 15; /* Size of the configuration item */
        quint8_t *value;     /* Memory address of the configuration item */
    } Quos_dsKVItem_t;

    typedef struct
    {
        quint32_t mask;
        quint8_t buf[1];
    } quos_dsKVData_t;

    /**
     * @brief Quos_dsKVReadCB_f is a callback function type for reading operations from a data store.
     *
     * This function type is used to define the interface for reading data from a specific location in the data store.
     * It is designed to be used by modules or components that need to access data from the data store in a structured manner.
     *
     * @param name A string identifier for the data to be read. This could be a file name, a key, or any other identifier
     *             that the data store uses to organize and retrieve data.
     * @param offset The starting position from which to begin reading the data. This allows for reading partial content
     *               of the data, starting from a specific point.
     * @param buf A buffer where the read data will be stored. The caller is responsible for ensuring that the buffer is
     *            large enough to hold the data that will be read.
     * @param bufLen The length of the buffer provided. This indicates the maximum amount of data that can be read in
     *               this operation.
     *
     * @return quint32_t The number of bytes actually read into the buffer. This can be used to determine how much data
     *                   was successfully retrieved.
     */
    typedef quint32_t (*Quos_dsKVWriteCB_f)(const char *name, quint32_t offset, const quint8_t *buf, quint32_t bufLen);

    /**
     * @brief Quos_dsKVReadCB_f is a callback function type for reading operations from a data store.
     *
     * This function type is used to define the interface for reading data from a specific location in the data store.
     * It is designed to be used by modules or components that need to access data from the data store in a structured manner.
     *
     * @param name A string identifier for the data to be read. This could be a file name, a key, or any other identifier
     *             that the data store uses to organize and retrieve data.
     * @param offset The starting position from which to begin reading the data. This allows for reading partial content
     *               of the data, starting from a specific point.
     * @param buf A buffer where the read data will be stored. The caller is responsible for ensuring that the buffer is
     *            large enough to hold the data that will be read.
     * @param bufLen The length of the buffer provided. This indicates the maximum amount of data that can be read in
     *               this operation.
     *
     * @return quint32_t The number of bytes actually read into the buffer. This can be used to determine how much data
     *                   was successfully retrieved.
     */
    typedef quint32_t (*Quos_dsKVReadCB_f)(const char *name, quint32_t offset, quint8_t *buf, quint32_t bufLen);

    /**
     * @brief Converts data into key-value pairs and stores them in the specified key-value table.
     *
     * This function parses the given data in key-value format and stores the parsed key-value pairs
     * into the specified key-value table. It ensures that the operation does not exceed the bounds
     * of the table by considering the length of the data and the size of the key-value table.
     *
     * @param kvTable Pointer to the key-value table where the parsed key-value pairs will be stored.
     * @param kvTableNum The size of the key-value table, indicating the maximum number of key-value pairs it can hold.
     * @param KVData Pointer to the data to be parsed, which should be organized in key-value format.
     * @param len The length of the data to be parsed, in bytes.
     *
     * @return No return value.
     */
    void Quos_dsData2KV(Quos_dsKVItem_t *kvTable, quint8_t kvTableNum, quos_dsKVData_t *KVData, quint32_t len);

    /**
     * @brief Calculate the total length of data in a key-value table
     *
     * This function iterates through the provided key-value table and calculates the total length of the data portion in all key-value pairs.
     * It is primarily used to determine the total space required for storing or transmitting this data.
     *
     * @param kvTable Pointer to the key-value table, where each element contains key and value data
     * @param kvTableNum The number of elements in the key-value table
     *
     * @return quint32_t Returns the total length of the data portion in all key-value pairs
     */
    quint32_t Quos_dsKV2DataLen(Quos_dsKVItem_t *kvTable, quint8_t kvTableNum);

    /**
     * @brief Calculate the maximum data length among all key-value pairs in the given table.
     *
     * This function iterates through the provided key-value table and computes the maximum data length
     * among all key-value pairs. It is typically used to determine the required buffer size for storing
     * or transmitting key-value data.
     *
     * @param kvTable Pointer to the key-value table, which contains multiple key-value items.
     * @param kvTableNum The number of key-value items in the table.
     *
     * @return quint32_t The maximum data length found in the key-value table.
     */
    quint32_t Quos_dsKV2DataLenMax(Quos_dsKVItem_t *kvTable, quint8_t kvTableNum);

    /**
     * @brief Convert a key-value table to data format
     *
     * This function transforms the key-value table into a specific data format based on the provided mask and output data structure.
     * The conversion process filters the key-value table entries using the mask and stores the matching data into the output structure.
     *
     * @param kvTable Pointer to the key-value table, which contains multiple key-value items
     * @param kvTableNum The number of items in the key-value table
     * @param mask A mask used to filter key-value table entries; only entries matching the mask will be processed
     * @param KVData Pointer to the output data structure, used to store the converted data
     *
     * @return Returns a 32-bit unsigned integer indicating the status or result of the conversion
     */
    quint32_t Quos_dsKV2Data(Quos_dsKVItem_t *kvTable, quint8_t kvTableNum, quint32_t mask, quos_dsKVData_t *KVData);

    /**
     * Creates a key-value pair data structure with specified parameters.
     *
     * This function initializes a key-value pair context object. It validates input parameters, registers necessary kernels and mutexes,
     * allocates memory for the context object and its properties, and links the object to the existing data structure.
     *
     * @param fd Pointer to the context object pointer, used to return the created context object.
     * @param nameA Primary name identifier for the key-value pair, cannot be NULL.
     * @param nameB Secondary name identifier for the key-value pair, can be NULL.
     * @param mask Configuration mask for controlling the behavior of the key-value pair.
     * @param write Callback function pointer for writing operations, can be NULL.
     * @param read Callback function pointer for reading operations, cannot be NULL.
     * @param aesKey Pointer to the AES key for encryption, can be NULL.
     *
     * @return Returns an operation result code, indicating the success or failure of the operation.
     */
    oprt_ret Quos_dsKVCreate(void **fd, const char *nameA, const char *nameB, quint32_t mask, Quos_dsKVWriteCB_f write, Quos_dsKVReadCB_f read);

    /**
     * set  AES key for encryption.
     *
     * @param fd  A pointer to the file descriptor associated with the DS KV context.
     * @param aesKey Pointer to the AES key for encryption, can be NULL.
     *
     * @return Returns an operation result code, indicating the success or failure of the operation.
     */
    oprt_ret Quos_dsKVSetKey(void *fd, const quint8_t *aesKey);
    /**
     * Adds an item to the Data Storage (DS) key-value (KV) table.
     *
     * This function adds a key-value pair to the DS KV table associated with a specific file descriptor.
     * It performs parameter validation, checks for existing IDs, reallocates memory if necessary, and updates the KV table.
     *
     * @param fd A pointer to the file descriptor associated with the DS KV context.
     * @param id The ID of the key-value pair to add.
     * @param isString A boolean indicating whether the value is a string.
     * @param value A pointer to the value of the key-value pair.
     * @param len The length of the value.
     * @return Returns an operation result code indicating success or failure.
     *
     * Note:
     * - The function first checks if the length parameter len has the high bit set (0x8000) or if the value or fd pointer is NULL.
     * - It then locks a mutex for thread safety and attempts to retrieve the DS KV context associated with the fd.
     * - If the context is not found, it logs an error and returns an invalid context error code.
     * - If an item with the same ID already exists in the KV table, it logs information and returns success without adding a duplicate.
     * - If the KV table needs to be expanded, it attempts to reallocate memory.
     * - If memory reallocation fails, it logs an error and returns a memory allocation failure error code.
     * - Finally, it adds the new key-value pair to the KV table, updates the table size, and unlocks the mutex.
     */
    oprt_ret Quos_dsKVItemAdd(void *fd, quint8_t id, qbool isString, void *value, quint16_t len);

    /**
     * @brief Read key-value data from the data store.
     *
     * This function reads the key-value data associated with the given file descriptor from the data store.
     * It first acquires a mutex lock to ensure thread safety, then validates the context, and reads the data.
     * If the data is valid, it converts the data to key-value table format and returns successfully.
     *
     * @param fd File descriptor for the data store.
     * @return Oprt_ret Operation result, indicating success or failure.
     */
    oprt_ret Quos_dsKVRead(void *fd);

    /**
     * Writes data to the data store.
     *
     * This function attempts to write data to the data store by saving the context associated with the provided file descriptor.
     * It first acquires a mutex to ensure thread safety, then retrieves the context based on the file descriptor,
     * and finally calls the data store save function. If the context is not found, it returns an invalid context error.
     * After attempting to save, it resumes the kernel and releases the mutex before returning the operation result.
     *
     * @param fd A pointer to the file descriptor, representing the data to be written.
     * @return Returns the result of the operation, which could be a success or various error codes.
     */
    oprt_ret Quos_dsKVWrite(void *fd);

    /**
     * @brief Synchronizes the data of a specified file descriptor with storage.
     *
     * This function aims to synchronize the data associated with a given file descriptor to ensure
     * that all data is correctly saved to storage. It first acquires a mutex to ensure thread safety,
     * then checks if the context corresponding to the file descriptor exists, and if so, determines
     * whether there is data waiting to be saved based on the saveFlag. If data needs to be saved,
     * it calls the quos_dsKVSave function to perform the save operation and updates the saveFlag accordingly.
     * If the context does not exist, it returns an invalid context error.
     *
     * @param fd File descriptor pointer, identifying the context to be synchronized.
     * @return oprt_ret Returns the result of the operation, including communication errors, invalid contexts, and successful operations.
     */
    oprt_ret Quos_dsKVFsync(void *fd);

    /**
     * @brief Clear the key-value table in a specified context.
     *
     * This function aims to clear all the values in the key-value table of a given context. It first acquires a lock to ensure thread safety,
     * then checks if the context is valid. If valid, it clears all values in the key-value table of that context and sets the save flag to TRUE,
     * indicating that the context needs to be saved. Finally, it releases the lock and returns the execution result.
     *
     * @param fd Pointer to the context to be cleared.
     * @return oprt_ret Returns the result of the operation, including success, common error, or invalid context error.
     */
    oprt_ret Quos_dsKVClear(void *fd);
#ifdef __cplusplus
}
#endif

#endif /* __QUOS_DSKV_H__ */
