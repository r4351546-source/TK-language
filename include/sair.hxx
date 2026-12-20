#pragma once

/* SPDX-License-Identifier: Apache-2.0
 * SAIR(Semantic Analysis for Intermediate Represantation(IR)) - the part of tkl safetifier 
 * SAIR analyses IR for memory leaks and memory-related error
 * path: compiler/tkc_static_analysis/safetifier/sair/
 */

#include "compiler/tkc_static_analysis/safetifier/sair/cfg/engine/cfg.hxx"
#include "compiler/tkc_static_analysis/safetifier/sair/cfg/engine/edge.hxx"
#include "compiler/tkc_static_analysis/safetifier/sair/cfg/analysis/cfg.h"
#include "compiler/tkc_static_analysis/safetifier/sair/cfg/analysis/dataflow/solver/solver.hxx"
#include "compiler/tkc_static_analysis/safetifier/sair/analyses/uaf/uaf_methods.h"
#include "compiler/tkc_static_analysis/safetifier/sair/analyses/uaf/uaf_state.h"

