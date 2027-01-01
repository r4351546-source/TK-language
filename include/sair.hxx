#pragma once

/* SPDX-License-Identifier: Apache-2.0
 * SAIR(Semantic Analysis for Intermediate Represantation(IR)) - the part of tkl safetifier 
 * SAIR analyses IR for memory leaks and memory-related error
 * path: compiler/tkc_static_analysis/safetifier/sair/
 */

#include "compiler/tkc_static_analysis/safetifier/sair/analyses/uaf/uaf_methods.h"
#include "compiler/tkc_static_analysis/safetifier/sair/analyses/uaf/uaf_state.h"
#include "compiler/tkc_static_analysis/safetifier/sair/analyses/memory_leaks/memory_leaks_types.hxx"
#include "compiler/tkc_static_analysis/safetifier/sair/analyses/memory_leaks/analyzer.hxx"
