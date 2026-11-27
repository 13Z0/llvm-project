// Work items that only exist for ending lifetimes must not count towards the
// step limit (max-nodes), otherwise enabling cfg-lifetime would reduce how much
// gets explored within the limit.
//
// The lifetimes end in the middle of a block (x0, x3), at the beginning of the
// block where the branches of an 'if' join (x1, x2, x4), and in a block of its
// own before the exit (x5).
// The step limits are chosen so that the exploration stops in the middle, at
// different points.
// In 'tailBranch', the step limit is reached right after the first path has
// left the block that only ends the lifetime of 'x' and reached the end of the
// function.

// DEFINE: %{analyzer} = %clang_analyze_cc1 %s \
// DEFINE:   -analyzer-checker=debug.AnalysisOrder \
// DEFINE:   -analyzer-config debug.AnalysisOrder:PreCall=true

// RUN: %{analyzer} -analyze-function='top()' \
// RUN:   -analyzer-config cfg-lifetime=false,max-nodes=28 \
// RUN:   2>%t.28.without
// RUN: %{analyzer} -analyze-function='top()' \
// RUN:   -analyzer-config cfg-lifetime=true,max-nodes=28 \
// RUN:   2>%t.28.with
// RUN: diff %t.28.without %t.28.with
// RUN: FileCheck --input-file=%t.28.with --check-prefix=LIMIT28 %s

// RUN: %{analyzer} -analyze-function='top()' \
// RUN:   -analyzer-config cfg-lifetime=false,max-nodes=76 \
// RUN:   2>%t.76.without
// RUN: %{analyzer} -analyze-function='top()' \
// RUN:   -analyzer-config cfg-lifetime=true,max-nodes=76 \
// RUN:   2>%t.76.with
// RUN: diff %t.76.without %t.76.with
// RUN: FileCheck --input-file=%t.76.with --check-prefix=LIMIT76 %s

// RUN: %{analyzer} -analyze-function='tailBranch()' \
// RUN:   -analyzer-config debug.AnalysisOrder:EndFunction=true \
// RUN:   -analyzer-config cfg-lifetime=false,max-nodes=13 2>%t.13.without
// RUN: %{analyzer} -analyze-function='tailBranch()' \
// RUN:   -analyzer-config debug.AnalysisOrder:EndFunction=true \
// RUN:   -analyzer-config cfg-lifetime=true,max-nodes=13 2>%t.13.with
// RUN: diff %t.13.without %t.13.with
// RUN: FileCheck --input-file=%t.13.with --check-prefix=LIMIT13 %s

bool coin();
void f0();
void f1();
void f2();
void f3();
void f4();
void f5();

void top() {
  {
    int x0 = 0;
    f0();
  }
  {
    int x1 = 0;
    if (coin())
      x1 = 1;
    else
      x1 = 2;
  }
  {
    int x2 = 0;
    if (coin())
      f1();
    else
      f2();
  }
  {
    int x3 = 0;
    f3();
  }
  {
    int x4 = 0;
    if (coin())
      x4 = 1;
    else
      x4 = 2;
  }
  {
    int x5 = 0;
    if (coin())
      f4();
    else
      f5();
  }
}

void tailBranch() {
  int x = 0;
  if (coin())
    f0();
  else
    f1();
}

// LIMIT28:     PreCall (f2)
// LIMIT28-NOT: PreCall (f3)

// LIMIT76:     PreCall (f1)
// LIMIT76-NOT: PreCall (f3)

// LIMIT13:     PreCall (f1)
// LIMIT13:     EndFunction
// LIMIT13-NOT: PreCall
