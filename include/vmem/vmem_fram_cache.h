/*
 * vmem_fram.h
 *
 *  Created on: Sep 28, 2016
 *      Author: johan
 */

#pragma once

#include <vmem/vmem.h>

enum {
	VMEM_FRAM_CACHE_EMPTY,
	VMEM_FRAM_CACHE_INITED,
};

typedef struct {
	uint32_t fram_addr;
	uint8_t *cache;
	int cache_status;
} vmem_fram_cache_driver_t;

#define VMEM_DEFINE_FRAM_CACHE(name_in, strname, fram_addr_in, size_in, _vaddr) \
    uint8_t vmem_##name_in##_cache[size_in] __attribute__((section(".noinit"))); \
	static vmem_fram_cache_driver_t vmem_##name_in##_driver = { \
		.fram_addr = fram_addr_in, \
		.cache = vmem_##name_in##_cache, \
		.cache_status = 0, \
	}; \
	__attribute__((section("vmem"))) \
	__attribute__((__aligned__(__alignof__(vmem_t)))) \
	__attribute__((used)) \
	const vmem_t vmem_##name_in = { \
		.type = VMEM_TYPE_FRAM_CACHE, \
		.read = vmem_fram_cache_read, \
		.write = vmem_fram_cache_write, \
		.vaddr = _vaddr, \
		.size = size_in, \
		.name = strname, \
		.ack_with_pull = 1, \
		.driver = &vmem_##name_in##_driver, \
	};

int vmem_fram_cache_read(const vmem_t * vmem, uint64_t addr, void * dataout, uint32_t len);
int vmem_fram_cache_write(const vmem_t * vmem, uint64_t addr, const void * datain, uint32_t len);
