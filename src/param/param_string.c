/*
 * param_str.c
 *
 *  Created on: Sep 30, 2016
 *      Author: johan
 */

#include <param/param_string.h>

#include <stdio.h>
#include <inttypes.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>
#include <ctype.h>
#include <csp/arch/csp_time.h>
#include <param/param.h>
#include <param/param_list.h>
#include <time.h>

#ifndef MIN
#define MIN(a,b) (((a)<(b))?(a):(b))
#endif

#ifndef SCNd8
#define __SCN8(x) __INT8 __STRINGIFY(x)
#define SCNd8       __SCN8(d)
#define SCNu8       __SCN8(u)
#define SCNx8       __SCN8(x)
#endif

static	int nibble(char c) {
	if (c >= '0' && c <= '9') return      c - '0';
	if (c >= 'A' && c <= 'F') return 10 + c - 'A';
	if (c >= 'a' && c <= 'f') return 10 + c - 'a';
	return -1;
}

static void format_float_value(char *out, int len, const char *format, double value)
{
	int written = snprintf(out, len, format, value);
	if (written < 0 || written >= len) {
		return;
	}

	char *end = out + strlen(out);
	char *exponent = strpbrk(out, "eE");
	if (exponent != NULL) {
		end = exponent;
	}
	char *decimal = memchr(out, '.', (size_t)(end - out));
	if (decimal == NULL) {
		return;
	}

	char *trimmed_end = end;
	while (trimmed_end > decimal + 2 && trimmed_end[-1] == '0') {
		trimmed_end--;
	}
	if (trimmed_end != end) {
		memmove(trimmed_end, end, strlen(end) + 1);
	}
}

void param_value_str(const param_t *param, unsigned int i, char * out, int len)
{
	switch (param->type) {
#define PARAM_SWITCH_SNPRINTF(casename, strtype, strcast, name) \
	case casename: \
		snprintf(out, len, strtype, (strcast) param_get_##name##_array(param, i)); \
		break;

	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_UINT8, "%"PRIu8, uint8_t, uint8)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_UINT16, "%"PRIu16, uint16_t, uint16)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_UINT32, "%"PRIu32, uint32_t, uint32)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_UINT64, "%"PRIu64, uint64_t, uint64)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_INT8, "%"PRId8, int8_t, int8)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_INT16, "%"PRId16, int16_t, int16)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_INT32, "%"PRId32, int32_t, int32)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_INT64, "%"PRId64, int64_t, int64)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_XINT8, "0x%"PRIX8, uint8_t, uint8)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_XINT16, "0x%"PRIX16, uint16_t, uint16)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_XINT32, "0x%"PRIX32, uint32_t, uint32)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_XINT64, "0x%"PRIX64, uint64_t, uint64)
	case PARAM_TYPE_FLOAT: {
		float val = param_get_float_array(param, i);
		if ((fabsf(val) < 0.00001) && (val != 0)) {
			format_float_value(out, len, "%e", val);
		} else {
			format_float_value(out, len, "%f", val);
		}
		break;
	}

	case PARAM_TYPE_DOUBLE: {
		double val = param_get_double_array(param, i);
		if ((fabs(val) < 0.00001) && (val != 0)) {
			format_float_value(out, len, "%.15e", val);
		} else {
			format_float_value(out, len, "%.15f", val);
		}
		break;
	}

	case PARAM_TYPE_DATA: {

		/* Prepend data with 0x */
		snprintf(out, len, "0x");
		len -= 2;
		out += 2;

		char data[param->array_size];
		param_get_data(param, data, param->array_size);
		int written;
		for (int i = 0; i < param->array_size && len >= 2; i++) {
			written = snprintf(out, len, "%02X", (unsigned char) data[i]);
			len -= written;
			out += written;
		}
		break;
	}

	default:
	case PARAM_TYPE_STRING:
		param_get_string(param, out, MIN(param->array_size, len));
		break;

#undef PARAM_SWITCH_SNPRINTF
	}
}

int param_str_to_value(param_type_e type, char *in, void *out) {
	switch (type) {

#define PARAM_SCANFU(casename, strtype, cast, name) \
	case casename: { \
	    for (size_t i = 0; i < strlen(in); i++) if (!isdigit(in[i])) return -1; \
		cast obj; \
		sscanf(in, strtype, &obj); \
		*(cast *) out = (cast) obj; \
		return sizeof(cast); \
	}

#define PARAM_SCANFD(casename, strtype, cast, name) \
	case casename: { \
	    for (size_t i = 0; i < strlen(in); i++) if (!isdigit(in[i]) && in[i] != '-' && in[i] != '+') return -1; \
		cast obj; \
		sscanf(in, strtype, &obj); \
		*(cast *) out = (cast) obj; \
		return sizeof(cast); \
	}

#define PARAM_SCANFX(casename, strtype, cast, name) \
	case casename: { \
	    if (in[0] != '0' || in[1] != 'x' || strlen(in) < 3) return -1; \
	    for (size_t i = 2; i < strlen(in); i++) if (!isxdigit(in[i])) return -1; \
		cast obj; \
		sscanf(in, strtype, &obj); \
		*(cast *) out = (cast) obj; \
		return sizeof(cast); \
	}

#define PARAM_SCANFF(casename, strtype, cast, name) \
	case casename: { \
		int numdots = 0; \
		for (size_t i = 0; i < strlen(in); i++) { \
			if (in[i] == ',') in[i] = '.'; \
			if (in[i] == '.') numdots++; \
	    	if (!isdigit(in[i]) && in[i] != '-' && in[i] != '+' && in[i] != '.' && in[i] != 'e' && in[i] != 'E') return -1; \
		} \
		if (numdots > 1) return -1; \
		cast obj; \
		sscanf(in, strtype, &obj); \
		*(cast *) out = (cast) obj; \
		return sizeof(cast); \
	}

	default:
	PARAM_SCANFU(PARAM_TYPE_UINT8, "%"SCNu8, uint8_t, uint8)
	PARAM_SCANFU(PARAM_TYPE_UINT16, "%"SCNu16, uint16_t, uint16)
	PARAM_SCANFU(PARAM_TYPE_UINT32, "%"SCNu32, uint32_t, uint32)
	PARAM_SCANFU(PARAM_TYPE_UINT64, "%"SCNu64, uint64_t, uint64)
	PARAM_SCANFD(PARAM_TYPE_INT8, "%"SCNd8, int8_t, int8)
	PARAM_SCANFD(PARAM_TYPE_INT16, "%"SCNd16, int16_t, int16)
	PARAM_SCANFD(PARAM_TYPE_INT32, "%"SCNd32, int32_t, int32)
	PARAM_SCANFD(PARAM_TYPE_INT64, "%"SCNd64, int64_t, int64)
	PARAM_SCANFX(PARAM_TYPE_XINT8, "0x%"SCNx8, uint8_t, uint8)
	PARAM_SCANFX(PARAM_TYPE_XINT16, "0x%"SCNx16, uint16_t, uint16)
	PARAM_SCANFX(PARAM_TYPE_XINT32, "0x%"SCNx32, uint32_t, uint32)
	PARAM_SCANFX(PARAM_TYPE_XINT64, "0x%"SCNx64, uint64_t, uint64)
	PARAM_SCANFF(PARAM_TYPE_FLOAT, "%f", float, float)
	PARAM_SCANFF(PARAM_TYPE_DOUBLE, "%lf", double, double)
#undef PARAM_SCANF

	case PARAM_TYPE_STRING:
		strcpy(out, in);
		return strlen(in);

	case PARAM_TYPE_DATA: {
		size_t len = strlen(in) / 2;

		if (2*len != strlen(in))
			return -1;

		for (size_t i = 0; i < len; i++) {
			int nibble1 = nibble(in[i*2]);
			int nibble2 = nibble(in[i*2+1]);
			if (nibble1 < 0 || nibble2 < 0) return -1;
			((char *) out)[i] = (nibble1 << 4) + nibble2;
		}

		return len;
	}

	}

	return 0;
}

void param_type_str(param_type_e type, char * out, int len)
{
	switch(type) {

#define PARAM_SWITCH_SNPRINTF(casename, name) \
	case casename: \
		snprintf(out, len, "%s", #name); \
		break;

	default:
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_UINT8,  u08)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_UINT16, u16)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_UINT32, u32)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_UINT64, u64)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_INT8,   i08)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_INT16,  i16)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_INT32,  i32)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_INT64,  i64)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_XINT8,  x08)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_XINT16, x16)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_XINT32, x32)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_XINT64, x64)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_FLOAT,  flt)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_DOUBLE, dbl)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_STRING, str)
	PARAM_SWITCH_SNPRINTF(PARAM_TYPE_DATA,   dat)
#undef PARAM_SWITCH_SNPRINTF
	}
}

static void param_print_value(FILE * file, const param_t * param, int offset) {

	if (param == NULL) {
		return;
	}

	fprintf(file, " = ");

	int count = (param->array_size > 0) ? param->array_size : 1;

	/* Treat data and strings as single parameters */
	if (param->type == PARAM_TYPE_DATA || param->type == PARAM_TYPE_STRING)
		count = 1;

	/* If offset is set, adjust count to only display one value */
	if (offset >= 0) {
		count = 1;
	}

	/* If offset is unset, start at zero and display all values */
	if (offset < 0) {
		offset = 0;
	}

	char value_str[1024] = {0};

	if (count > 1) {
		strcat(value_str, "[");
	}

	for(int i = offset; i < offset + count; i++) {
		char value[sizeof(value_str)];

		if(param->timestamp->tv_sec > 0 || *param->node == 0){
			param_value_str(param, i, value, sizeof(value));
			strcat(value_str, value);
		}
		else {
			strcat(value_str, "-");
		}
		if (i + 1 < count) {
			strcat(value_str, " ");
		}
	}

	if (count > 1) {
		strcat(value_str, "]");
	}

	if (param->unit != NULL && strlen(param->unit)) {
		strcat(value_str, " ");
		strcat(value_str, param->unit);
	}

	int remain = 20 - strlen(value_str);
	while(remain-- > 0) {
		strcat(value_str, " ");
	}

	fprintf(file, "%s", value_str);

}

void param_print_file(FILE* file, const param_t * param, int offset, int nodes[], int nodes_count, int verbose, uint32_t ref_timestamp)
{
	if (param == NULL)
		return;

	if(ref_timestamp > 0 && ref_timestamp > param->timestamp->tv_sec){
		fprintf(file, "\033[90m");
	} else {
		fprintf(file, "%s", param_mask_color(param));
	}

	/* Node/ID */
	if (verbose >= 1) {
		fprintf(file, " %3u:%-2u", param->id, *param->node);
	}

	/* Name */
	fprintf(file, "  %-20s", param->name);

	/* Value table */
	if (nodes_count > 0 && nodes != NULL) {
		for(int i = 0; i < nodes_count; i++) {
			param_t * specific_param = param_list_find_id(nodes[i], param->id);
			param_print_value(file, specific_param, offset);
		}

	/* Single value */
	} else {
		param_print_value(file, param, offset);
	}

	if (verbose >= 2) {
		/* Type */
		char type_str[11] = {0};
		param_type_str(param->type, type_str, 10);
		fprintf(file, " %s", type_str);

		/* Size */
		if (param->array_size > 1) {
			fprintf(file, "[%u]", param->array_size);
		}

		fprintf(file, "\t");

		if (param->mask > 0) {
			unsigned int mask = param->mask;

			fprintf(file, " ");

			if (mask & PM_READONLY) {
				mask &= ~ PM_READONLY;
				fprintf(file, "r");
			}

			if (mask & PM_REMOTE) {
				mask &= ~ PM_REMOTE;
				fprintf(file, "R");
			}

			if (mask & PM_CONF) {
				mask &= ~ PM_CONF;
				fprintf(file, "c");
			}

			if (mask & PM_TELEM) {
				mask &= ~ PM_TELEM;
				fprintf(file, "t");
			}

			if (mask & PM_HWREG) {
				mask &= ~ PM_HWREG;
				fprintf(file, "h");
			}

			if (mask & PM_ERRCNT) {
				mask &= ~ PM_ERRCNT;
				fprintf(file, "e");
			}

			if (mask & PM_SYSINFO) {
				mask &= ~ PM_SYSINFO;
				fprintf(file, "i");
			}

			if (mask & PM_SYSCONF) {
				mask &= ~ PM_SYSCONF;
				fprintf(file, "C");
			}

			if (mask & PM_WDT) {
				mask &= ~ PM_WDT;
				fprintf(file, "w");
			}

			if (mask & PM_DEBUG) {
				mask &= ~ PM_DEBUG;
				fprintf(file, "d");
			}

			if (mask & PM_ATOMIC_WRITE) {
				mask &= ~ PM_ATOMIC_WRITE;
				fprintf(file, "o");
			}

			if (mask & PM_CALIB) {
				mask &= ~ PM_CALIB;
				fprintf(file, "q");
			}

			if (mask & PM_CSP) {
				mask &= ~ PM_CSP;
				fprintf(file, "1");
			}

		}



	}

	if(verbose >= 4){
		if (param->timestamp->tv_sec > 0){
			struct tm timestamp;
			char timestamp_buffer[40];
			time_t param_timestamp = param->timestamp->tv_sec;
			struct tm timeinfo;
			timestamp = *localtime_r(&param_timestamp, &timeinfo);
			strftime(timestamp_buffer, sizeof(timestamp_buffer), "%a %Y-%m-%d %H:%M:%S %Z", &timestamp);

			fprintf(file, "\t%s", timestamp_buffer);
		}
		else{
			fprintf(file, "\t%s", "-");
		}
	}

	if ((verbose >= 3) && (param->docstr != NULL)) {
		fprintf(file, "\t\t%s", param->docstr);
	}

	fprintf(file, "%s", param_mask_color_off());

	fprintf(file, "\n");

}

void param_print(const param_t * param, int offset, int nodes[], int nodes_count, int verbose, uint32_t ref_timestamp) {

	param_print_file(stdout, param, offset, nodes, nodes_count, verbose, ref_timestamp);
}

uint32_t param_maskstr_to_mask(const char * str) {

	if (str == NULL)
		return 0xFFFFFFFF;

	/* Try to parse as hex number */
	if (str[0] == '0' && (str[1] == 'X' || str[1] == 'x')) {
		return (int) strtol(str, NULL, 16);
	}

	uint32_t mask = 0;

	/* Otherwise, parse as letters */
	if (strchr(str, 'r')) mask |= PM_READONLY;
	if (strchr(str, 'R')) mask |= PM_REMOTE;
	if (strchr(str, 'c')) mask |= PM_CONF;
	if (strchr(str, 't')) mask |= PM_TELEM;
	if (strchr(str, 'h')) mask |= PM_HWREG;
	if (strchr(str, 'e')) mask |= PM_ERRCNT;
	if (strchr(str, 'i')) mask |= PM_SYSINFO;
	if (strchr(str, 'C')) mask |= PM_SYSCONF;
	if (strchr(str, 'w')) mask |= PM_WDT;
	if (strchr(str, 'd')) mask |= PM_DEBUG;
	if (strchr(str, 'q')) mask |= PM_CALIB;
	if (strchr(str, 'o')) mask |= PM_ATOMIC_WRITE;
	if (strchr(str, '1')) mask |= PM_PRIO1;
	if (strchr(str, '2')) mask |= PM_PRIO2;
	if (strchr(str, '3')) mask |= PM_PRIO3;
	if (strchr(str, 'A')) mask |= 0xFFFFFFFF;
	if (strchr(str, '1')) mask |= PM_CSP;

	return mask;

}

uint32_t param_umaskstr_to_mask(const char * str) {

	uint32_t mask = 0;

	for (size_t i = 0; i < strlen(str); i++) {

		if (str[i] == '0') {
			/* strtol returns 0 for invalid characters, therefore handled independent */
			mask |= 1;
			continue;
		}
		char strdigit[2] = {str[i], '\0'};
		long digit = strtol(strdigit, NULL, 16);
		if (digit > 0 && digit < 16) {
			mask |= 1 << digit;
		}
	}

	return mask << PM_USER_FLAGS_OFFSET;
}

uint32_t param_typestr_to_typeid(const char * str) {

	if (str == NULL)
		return PARAM_TYPE_INVALID;

	if (strcmp(str, "uint8") == 0) return PARAM_TYPE_UINT8;
	if (strcmp(str, "uint16") == 0) return PARAM_TYPE_UINT16;
	if (strcmp(str, "uint32") == 0) return PARAM_TYPE_UINT32;
	if (strcmp(str, "uint64") == 0) return PARAM_TYPE_UINT64;
	if (strcmp(str, "int8") == 0) return PARAM_TYPE_INT8;
	if (strcmp(str, "int16") == 0) return PARAM_TYPE_INT16;
	if (strcmp(str, "int32") == 0) return PARAM_TYPE_INT32;
	if (strcmp(str, "int64") == 0) return PARAM_TYPE_INT64;
	if (strcmp(str, "xint8") == 0) return PARAM_TYPE_XINT8;
	if (strcmp(str, "xint16") == 0) return PARAM_TYPE_XINT16;
	if (strcmp(str, "xint32") == 0) return PARAM_TYPE_XINT32;
	if (strcmp(str, "xint64") == 0) return PARAM_TYPE_XINT64;
	if (strcmp(str, "float") == 0) return PARAM_TYPE_FLOAT;
	if (strcmp(str, "double") == 0) return PARAM_TYPE_DOUBLE;
	if (strcmp(str, "string") == 0) return PARAM_TYPE_STRING;
	if (strcmp(str, "data") == 0) return PARAM_TYPE_DATA;

	if (strcmp(str, "u08") == 0) return PARAM_TYPE_UINT8;
	if (strcmp(str, "u16") == 0) return PARAM_TYPE_UINT16;
	if (strcmp(str, "u32") == 0) return PARAM_TYPE_UINT32;
	if (strcmp(str, "u64") == 0) return PARAM_TYPE_UINT64;
	if (strcmp(str, "i08") == 0) return PARAM_TYPE_INT8;
	if (strcmp(str, "i16") == 0) return PARAM_TYPE_INT16;
	if (strcmp(str, "i32") == 0) return PARAM_TYPE_INT32;
	if (strcmp(str, "i64") == 0) return PARAM_TYPE_INT64;
	if (strcmp(str, "x08") == 0) return PARAM_TYPE_XINT8;
	if (strcmp(str, "x16") == 0) return PARAM_TYPE_XINT16;
	if (strcmp(str, "x32") == 0) return PARAM_TYPE_XINT32;
	if (strcmp(str, "x64") == 0) return PARAM_TYPE_XINT64;
	if (strcmp(str, "flt") == 0) return PARAM_TYPE_FLOAT;
	if (strcmp(str, "dbl") == 0) return PARAM_TYPE_DOUBLE;
	if (strcmp(str, "str") == 0) return PARAM_TYPE_STRING;
	if (strcmp(str, "dat") == 0) return PARAM_TYPE_DATA;

	return PARAM_TYPE_INVALID;

}

const char * param_mask_color(const param_t *param) {
    unsigned int mask = param->mask;

    if (mask & PM_CONF) {
        return "\033[33m";
    }

    if (mask & PM_TELEM) {
        return "\033[32m";
    }

    if (mask & PM_HWREG) {
        return "\033[31m";
    }

    if (mask & PM_DEBUG) {
        return "\033[36m";
    }

	return "\033[0m";

}

const char * param_mask_color_off(void) {
	return "\033[0m";
}
