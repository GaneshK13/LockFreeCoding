#include <pthread.h>
#include <sched.h>
#include <cstdint>
#include <stdexcept>

void pin_thread_to_core(pthread_t thread, int core_id)
{
	cpu_set_t cpuset;
	CPU_ZERO(&cpuset);
	CPU_SET(core_id, &cpuset);
	
	if (pthread_setaffinity_np(thread, sizeof(cpu_set_t), &cpuset) != 0)
		throw std::runtime_error("Failed to set thread affinity");
}

void set_realtime_priority(pthread_t thread, int priority)
{
	sched_param param{};
	param.sched_priority = priority;
	
	if (pthread_setschedparam(thread, SCHED_FIFO, &param) != 0)
		throw std::runtime_error("Failed to set real time scheduling policy");
}

void configure_critical_thread(pthread_t thread, int core_id, int rt_prioriy)
{
	pin_thread_to_core(thread, core_id);
	set_realtime_priority(thread, rt_prioriy);
}