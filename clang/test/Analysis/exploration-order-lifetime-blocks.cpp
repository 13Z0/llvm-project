// Blocks that only end lifetimes must not affect the exploration order,
// otherwise enabling cfg-lifetime would change which paths are explored first
// and, with a limited budget, which paths are explored at all.

// DEFINE: %{analyzer} = %clang_analyze_cc1 %s \
// DEFINE:   -analyzer-checker=debug.AnalysisOrder \
// DEFINE:   -analyzer-config debug.AnalysisOrder:PreCall=true

// RUN: %{analyzer} -analyzer-config exploration_strategy=unexplored_first_queue \
// RUN:   -analyzer-config cfg-lifetime=false 2>%t.queue.without
// RUN: %{analyzer} -analyzer-config exploration_strategy=unexplored_first_queue \
// RUN:   -analyzer-config cfg-lifetime=true 2>%t.queue.with
// RUN: diff %t.queue.without %t.queue.with
// RUN: FileCheck --input-file=%t.queue.with %s

// RUN: %{analyzer} \
// RUN:   -analyzer-config exploration_strategy=unexplored_first_location_queue \
// RUN:   -analyzer-config cfg-lifetime=false 2>%t.location.without
// RUN: %{analyzer} \
// RUN:   -analyzer-config exploration_strategy=unexplored_first_location_queue \
// RUN:   -analyzer-config cfg-lifetime=true 2>%t.location.with
// RUN: diff %t.location.without %t.location.with
// RUN: FileCheck --input-file=%t.location.with %s

bool coin();
void a();
void b();
void c();
void d();
void e();
void end();

// The branches of the second inner 'if' join in a block that only ends the
// lifetime of 'y', and the 'a()' path joins them in the block of 'end()'.
// Entering the former must not count as a visit of its own, otherwise the
// second path through it is held back there, and the 'a()' path reaches
// 'end()' before it.
void top() {
  if (coin()) {
    a();
  } else {
    int y = 0;
    if (coin())
      b();
    else
      c();
    if (coin())
      d();
    else
      e();
  }
  end();
}

// CHECK:      PreCall (coin) [SimpleFunctionCall]
// CHECK-NEXT: PreCall (coin) [SimpleFunctionCall]
// CHECK-NEXT: PreCall (c) [SimpleFunctionCall]
// CHECK-NEXT: PreCall (coin) [SimpleFunctionCall]
// CHECK-NEXT: PreCall (e) [SimpleFunctionCall]
// CHECK-NEXT: PreCall (end) [SimpleFunctionCall]
// CHECK-NEXT: PreCall (d) [SimpleFunctionCall]
// CHECK-NEXT: PreCall (b) [SimpleFunctionCall]
// CHECK-NEXT: PreCall (a) [SimpleFunctionCall]
// CHECK-NEXT: PreCall (coin) [SimpleFunctionCall]
// CHECK-NEXT: PreCall (end) [SimpleFunctionCall]
// CHECK-NEXT: PreCall (end) [SimpleFunctionCall]
// CHECK-NOT:  PreCall
