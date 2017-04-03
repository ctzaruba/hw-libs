#include "WorkerThread.h"

Thread	*WorkerThread::_thread_worker;

void WorkerThread::init(){

	WorkerThread::_thread_worker = new Thread(osPriorityLow, 4096);
	WorkerThread::_thread_worker->start(&WorkerThread::_thread_worker_function);

}

void WorkerThread::_thread_worker_function(){
	while(1){
		Thread::wait(100);
	}
}

uint32_t WorkerThread::get_stack_size(void) {
	return _thread_worker->stack_size();
}

uint32_t WorkerThread::get_free_stack(void) {
	return _thread_worker->free_stack();
}

uint32_t WorkerThread::get_used_stack(void) {
	return _thread_worker->used_stack();
}

uint32_t WorkerThread::get_max_stack(void) {
	return _thread_worker->max_stack();
}

Thread::State WorkerThread::get_state(void){
	return _thread_worker->get_state();
}

osPriority WorkerThread::get_priority(void){
	return _thread_worker->get_priority();
}
