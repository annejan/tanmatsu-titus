// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#include <stdio.h>

// A name without a folder is a file of the game.
FILE* tt_fopen(const char* path, const char* mode);
