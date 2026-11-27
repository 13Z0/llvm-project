// The inlining heuristics classify functions by the number of CFG blocks.
// Blocks that only end lifetimes must not count, otherwise enabling
// cfg-lifetime would change which functions get inlined.
//
// 'tailBranch' has 5 blocks, plus 1 block that only ends the lifetime of 'x'.
// Each heuristic is tested with a threshold that counting the lifetime-only
// block would cross, and with a threshold 1 block lower to show that the
// threshold is in effect.

// DEFINE: %{analyzer} = %clang_analyze_cc1 %s \
// DEFINE:   -analyzer-checker=core,debug.ExprInspection \
// DEFINE:   -analyzer-config eagerly-assume=false

// RUN: %{analyzer} -analyzer-config cfg-lifetime=false,max-inlinable-size=5 \
// RUN:   -verify=inlined
// RUN: %{analyzer} -analyzer-config cfg-lifetime=true,max-inlinable-size=5 \
// RUN:   -verify=inlined
// RUN: %{analyzer} -analyzer-config cfg-lifetime=true,max-inlinable-size=4 \
// RUN:   -verify=huge

// RUN: %{analyzer} -analyzer-config max-times-inline-large=0 \
// RUN:   -analyzer-config cfg-lifetime=false \
// RUN:   -analyzer-config min-cfg-size-treat-functions-as-large=6 \
// RUN:   -verify=inlined
// RUN: %{analyzer} -analyzer-config max-times-inline-large=0 \
// RUN:   -analyzer-config cfg-lifetime=true \
// RUN:   -analyzer-config min-cfg-size-treat-functions-as-large=6 \
// RUN:   -verify=inlined
// RUN: %{analyzer} -analyzer-config max-times-inline-large=0 \
// RUN:   -analyzer-config cfg-lifetime=true \
// RUN:   -analyzer-config min-cfg-size-treat-functions-as-large=5 \
// RUN:   -verify=large

// RUN: %{analyzer} -analyzer-inline-max-stack-depth=0 \
// RUN:   -analyzer-config cfg-lifetime=false,ipa-always-inline-size=5 \
// RUN:   -verify=inlined
// RUN: %{analyzer} -analyzer-inline-max-stack-depth=0 \
// RUN:   -analyzer-config cfg-lifetime=true,ipa-always-inline-size=5 \
// RUN:   -verify=inlined
// RUN: %{analyzer} -analyzer-inline-max-stack-depth=0 \
// RUN:   -analyzer-config cfg-lifetime=true,ipa-always-inline-size=4 \
// RUN:   -verify=notsmall

void clang_analyzer_eval(bool);

int global;

void tailBranch(int c) {
  int x = c;
  if (x)
    global = 1;
  else
    global = 2;
}

void caller() {
  tailBranch(1);
  clang_analyzer_eval(global == 1);
  // inlined-warning@-1 {{TRUE}}
  // large-warning@-2 {{TRUE}}
  // huge-warning@-3 {{UNKNOWN}}
  // notsmall-warning@-4 {{UNKNOWN}}

  // With max-times-inline-large=0, a large function is inlined only once.
  tailBranch(1);
  clang_analyzer_eval(global == 1);
  // inlined-warning@-1 {{TRUE}}
  // large-warning@-2 {{UNKNOWN}}
  // huge-warning@-3 {{UNKNOWN}}
  // notsmall-warning@-4 {{UNKNOWN}}
}
