// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// In front of every file of the engine (-include). The badge has no working
// folder, no terminal and no process that can end: tt_files.c has the
// functions that take their place.

#pragma once

// These first: the names below are macros from here on.
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

FILE* tt_fopen(const char* path, const char* mode);
int   tt_printf(const char* format, ...) __attribute__((format(printf, 1, 2)));
int   tt_fprintf(FILE* f, const char* format, ...) __attribute__((format(printf, 2, 3)));
void  tt_exit(int status) __attribute__((noreturn));

#define fopen   tt_fopen
#define printf  tt_printf
#define fprintf tt_fprintf
#define exit    tt_exit

#include "tt_engine.h"
