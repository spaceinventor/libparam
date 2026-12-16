/*
 * vmem_file.h
 *
 *  Created on: Aug 30, 2018
 *      Author: johan
 */

#ifndef LIB_PARAM_INCLUDE_VMEM_VMEM_FILE_H_
#define LIB_PARAM_INCLUDE_VMEM_VMEM_FILE_H_

#include <vmem/vmem.h>
#include <stdint.h>
#include <stdio.h>
#if UINTPTR_MAX == 0xFFFFFFFFFFFFFFFFULL
#define __64BIT__ 1
#else
#define __64BIT__ 0
#endif

#if __64BIT__
#define VMEM_FILE_VADDR_INITIALIZER(name_in) \
		.vaddr = (uint64_t)vmem_##name_in##_buf
#else
#define VMEM_FILE_VADDR_INITIALIZER(name_in) \
		.vaddr32 = (uint32_t)vmem_##name_in##_buf, \
		.vaddr_pad = 0
#endif

typedef struct {
	void * physaddr;
	char * filename;
	FILE * stream;
} vmem_file_driver_t;

void vmem_file_init(const vmem_t * vmem);
int vmem_file_read(const vmem_t * vmem, uint64_t addr, void * dataout, uint32_t len);
int vmem_file_write(const vmem_t * vmem, uint64_t addr, const void * datain, uint32_t len);

#define VMEM_DEFINE_FILE(name_in, strname, filename_in, size_in) \
	uint8_t vmem_##name_in##_buf[size_in] = {}; \
	static vmem_file_driver_t vmem_##name_in##_driver = { \
		.physaddr = vmem_##name_in##_buf, \
		.filename = filename_in, \
	}; \
	__attribute__((section("vmem"))) \
 	__attribute__((aligned(__alignof__(vmem_t)))) \
 	__attribute__((used)) \
	const vmem_t vmem_##name_in = { \
		.type = VMEM_TYPE_FILE, \
		.read = vmem_file_read, \
		.write = vmem_file_write, \
		VMEM_FILE_VADDR_INITIALIZER(name_in), \
		.size = size_in, \
		.name = strname, \
		.ack_with_pull = 1, \
		.driver = &vmem_##name_in##_driver, \
	};

#define VMEM_DEFINE_FILE_VADDR(name_in, strname, filename_in, size_in, fixed_vaddr) \
	uint8_t vmem_##name_in##_buf[size_in] = {}; \
	static vmem_file_driver_t vmem_##name_in##_driver = { \
		.physaddr = vmem_##name_in##_buf, \
		.filename = filename_in, \
	}; \
	__attribute__((section("vmem"))) \
 	__attribute__((aligned(__alignof__(vmem_t)))) \
 	__attribute__((used)) \
	const vmem_t vmem_##name_in = { \
		.type = VMEM_TYPE_FILE, \
		.read = vmem_file_read, \
		.write = vmem_file_write, \
		.vaddr = (uint64_t)fixed_vaddr, \
		.size = size_in, \
		.name = strname, \
		.ack_with_pull = 1, \
		.driver = &vmem_##name_in##_driver, \
	};

#endif /* LIB_PARAM_INCLUDE_VMEM_VMEM_FILE_H_ */
