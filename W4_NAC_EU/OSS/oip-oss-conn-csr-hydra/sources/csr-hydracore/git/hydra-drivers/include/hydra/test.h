/*
 * Hydra driver -- infrastructure for unit tests.
 *
 * Copyright (c) 2010-2015 The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
 * BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#ifndef HYDRA_TEST_H
#define HYDRA_TEST_H

#include <oska/trace.h>

/**
 * @defgroup test Unit/module Test Infrastructure
 */
/*@{*/

/**
 * The result of a test.
 */
enum test_result {
	TEST_PASS,   /**< Test passed. */
	TEST_FAIL,   /**< Test failed. */
	TEST_ABORT,  /**< Error occured before the test was started. */
	TEST_SILENT, /**< Do not report test status. */
};

struct test_entry {
	const char       *name;
	enum test_result (*run)(void);
};

struct test_return {
	enum test_result result;
	unsigned int     flags;
	size_t           text_size;
	char             *test_text;
};

enum loopback_exit {
	TIMED,
	ITERATION,
};

struct test_loopback {
	enum loopback_exit l;
	unsigned int       exit_time;
	unsigned int       exit_iterations;
};

enum test_state {
	DEFAULT,
	AWAITING_LOOPBACK_SET,
	LOOPBACK_SET,
	READY,
	PROCESSING,
	BUSY,
	AWAITING_PARAMS,
};

struct test_init {
	unsigned int         test_id;
	char                 test_pretty_name[100];
	struct test_loopback *loopback; /**< NULL implies loopback is disabled. */
	enum test_state      state;
	void                 *additional_params;
	struct test_return   r;
	struct test_init     *next;
};



/**
 * Define a test.
 *
 * The test function should have a prototype of
 *
 *    enum test_result (*func)(void)
 *
 * The test entries are placed into a "tests" section and the test
 * harness can iterate through all entries placed in the section.
 */
#define TEST(test) \
	struct test_entry __test_ ## test __attribute__((section("tests"))) = \
	{ \
		.name = # test,                                                  \
		.run = test,                                                    \
	}

/**
 * A service class for a test service.
 */
#define TEST_SERVICE_CLASS 0xFFFF

/*@}*/

#endif /* #ifndef HYDRA_TEST_H */
