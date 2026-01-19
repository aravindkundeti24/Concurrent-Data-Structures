#include "bench.h"
// #include "dummy.h"
#include "stack_lock.h"
#include "queue_lock.h"
#include "stack_lf_smr.h"
#include "queue_lf_smr.h" 
#include "stack_lf_aba.h"
#include "queue_lf_aba.h"

static void run_stack_lock(void) {
    StackLock *s = sl_create();
    bm_register_object_api(sl_push, sl_pop);
    bm_results *res = bm_run_benchmark(16, 100000000, s);
    printf("Q5.1 Stack (lock-based) Time: %f\n", res->operation_throughput);
}

static void run_queue_lock(void) {
    QueueLock *q = ql_create();
    bm_register_object_api(ql_enqueue, ql_dequeue);
    bm_results *res = bm_run_benchmark(16, 100000000, q);
    printf("Q5.2 Queue (lock-based) Time: %f\n", res->operation_throughput);
}

static void run_stack_lf_smr(void) {
    stack_lf_smr *s = stack_lf_create();
    bm_register_object_api(stack_lf_push, stack_lf_pop);
    bm_results *res = bm_run_benchmark(16, 100000000, s);
    printf("Q5.3 Stack (lock-free + SMR) Time: %f\n", res->operation_throughput);
}

static void run_queue_lf_smr(void) {
    queue_lf_smr *q = queue_lf_create();
    bm_register_object_api(queue_lf_enqueue, queue_lf_dequeue);
    bm_results *res = bm_run_benchmark(16, 100000000, q);
    printf("Q5.4 Queue (lock-free + SMR) Time: %f\n", res->operation_throughput);
}

static void run_stack_lf_aba(void) {
    stack_lf_aba *s = stack_lf_aba_create();
    bm_register_object_api(stack_lf_aba_push, stack_lf_aba_pop);
    bm_results *res = bm_run_benchmark(16, 100000000, s);
    printf("Q5.5 Stack (lock-free + ABA + recycle) Time: %f\n", res->operation_throughput);
}

static void run_queue_lf_aba(void) {
    queue_lf_aba *q = queue_lf_aba_create();
    bm_register_object_api(queue_lf_aba_enqueue, queue_lf_aba_dequeue);
    bm_results *res = bm_run_benchmark(16, 100000000, q);
    printf("Q5.6 Queue (lock-free + ABA + recycle) Time: %f\n", res->operation_throughput);
}

int main(int argc, char **argv) {
    run_stack_lock();  
    run_queue_lock();
    run_stack_lf_smr();
    run_queue_lf_smr();
    run_stack_lf_aba();
    run_queue_lf_aba();
	return 0;
}

