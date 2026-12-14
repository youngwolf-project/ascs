/*
 * log.h
 *
 *  Created on: 2026-12-23
 *      Author: youngwolf
 *		email: mail2tao@163.com
 *		QQ: 676218192
 *		Community on QQ: 198941541
 *
 * default log implementation.
 */

#ifndef _ASCS_LOG_H_
#define _ASCS_LOG_H_

#include <time.h>
#include <stdio.h>
#include <assert.h>
#include <stdarg.h>
#include <string.h>

#include <thread>
#include <sstream>
#include <iterator>

#include "config.h"

namespace ascs
{

class log_formater
{
public:
	static void to_time_str(time_t time, std::stringstream& os)
	{
		char time_buff[64];
#if defined(_MSC_VER) || defined(__MSVCRT__)
		ctime_s(time_buff, sizeof(time_buff), &time);
#else
		ctime_r(&time, time_buff);
#endif
		auto len = strlen(time_buff);
		assert(len > 0);
		if ('\n' == *std::next(time_buff, --len))
			*std::next(time_buff, len) = '\0';

		os << time_buff;
	}

	static void all_out(const char* head, char* buff, size_t buff_len, const char* fmt, va_list& ap)
	{
		assert(nullptr != buff && buff_len > 0);

		std::stringstream os;
		os.rdbuf()->pubsetbuf(buff, buff_len);

		if (nullptr != head)
			os << '[' << head << "] ";
		os << '[' << std::this_thread::get_id() << "] ";

		to_time_str(time(nullptr), os);
		os << " -> ";

#if defined(_MSVC_STL_VERSION) || defined(_LIBCPP_VERSION)
		os.rdbuf()->sgetn(buff, buff_len);
#endif
		auto len = (size_t) os.tellp();
		if (len >= buff_len)
			*std::next(buff, buff_len - 1) = '\0';
		else
			vsnprintf(std::next(buff, len), buff_len - len, fmt, ap);
	}
};

#define all_out_helper(head, buff, buff_len) va_list ap; va_start(ap, fmt); log_formater::all_out(head, buff, buff_len, fmt, ap); va_end(ap)
#define all_out_helper2(head) char output_buff[ASCS_UNIFIED_OUT_BUF_NUM]; all_out_helper(head, output_buff, sizeof(output_buff)); puts(output_buff)

#ifndef ASCS_CUSTOM_LOG
class unified_out
{
public:
#ifdef ASCS_NO_UNIFIED_OUT
	static void fatal_out(const char* fmt, ...) {}
	static void error_out(const char* fmt, ...) {}
	static void warning_out(const char* fmt, ...) {}
	static void info_out(const char* fmt, ...) {}
	static void debug_out(const char* fmt, ...) {}
#else
	static void fatal_out(const char* fmt, ...) {all_out_helper2(nullptr);}
	static void error_out(const char* fmt, ...) {all_out_helper2(nullptr);}
	static void warning_out(const char* fmt, ...) {all_out_helper2(nullptr);}
	static void info_out(const char* fmt, ...) {all_out_helper2(nullptr);}
	static void debug_out(const char* fmt, ...) {all_out_helper2(nullptr);}
#endif
};
#endif

} //namespace

#endif /* _ASCS_LOG_H_ */
