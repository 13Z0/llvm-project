// Lifetime ends at the beginning of a block must not delay the removal of dead
// bindings, which happens at the beginning of each block. Otherwise enabling
// cfg-lifetime would keep dead bindings for longer, so paths would merge later
// than without lifetimes, spending more of the analysis budget.
//
// The branches of the 'if' join in the block of the declaration of 'y', which
// begins with ending the lifetime of 'x'. The LiveSymbols callbacks show where
// dead bindings are removed.

// DEFINE: %{analyzer} = %clang_analyze_cc1 %s \
// DEFINE:   -analyzer-checker=debug.AnalysisOrder \
// DEFINE:   -analyzer-config debug.AnalysisOrder:LiveSymbols=true \
// DEFINE:   -analyzer-config debug.AnalysisOrder:PreCall=true

// RUN: %{analyzer} -analyzer-config cfg-lifetime=false 2>%t.without
// RUN: %{analyzer} -analyzer-config cfg-lifetime=true 2>%t.with
// RUN: diff %t.without %t.with
// RUN: FileCheck --input-file=%t.with %s

bool coin();
int n;

void top() {
  {
    int x = 0;
    if (coin())
      x = 1;
  }
  int y = n + 1;
}

// CHECK:      LiveSymbols
// CHECK-NEXT: LiveSymbols
// CHECK-NEXT: LiveSymbols
// CHECK-NEXT: PreCall (coin) [SimpleFunctionCall]
// CHECK-NEXT: LiveSymbols
// CHECK-NEXT: LiveSymbols
// CHECK-NEXT: LiveSymbols
// CHECK-NEXT: LiveSymbols
// CHECK-NEXT: LiveSymbols
// CHECK-NEXT: LiveSymbols
// CHECK-NOT:  {{.}}
