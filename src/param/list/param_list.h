/*
 * param_list.h
 *
 *  Created on: Jan 13, 2017
 *      Author: johan
 */

#ifndef LIB_PARAM_SRC_PARAM_PARAM_LIST_H_
#define LIB_PARAM_SRC_PARAM_PARAM_LIST_H_

#include <param/param.h>

typedef struct {
	uint16_t id;
	uint8_t type;
	uint8_t size;
	uint32_t mask;
	char name[PARAM_MAX_NAME_LEN];
} __attribute__((packed)) param_transfer_t;

typedef struct {
    uint16_t id;
    uint16_t node;
    uint8_t type;
    uint8_t size;
    uint32_t mask;
    char name[PARAM_MAX_NAME_LEN];
} __attribute__((packed)) param_transfer2_t;

typedef struct {
    uint16_t id;
    uint16_t node;
    uint8_t type;
    uint8_t size;
    uint32_t mask;
    char name[PARAM_MAX_NAME_LEN];
    uint8_t storage_type;
    char unit[PARAM_MAX_UNIT_LEN];
    char help[PARAM_MAX_HELP_LEN];
} __attribute__((packed)) param_transfer3_t;

#endif /* LIB_PARAM_SRC_PARAM_PARAM_LIST_H_ */
