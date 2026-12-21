#include "workerThread.hh"

#include "TRACE/trace.h"

#include <unistd.h>
#include <chrono>
#include <iostream>
#include <list>
#include <sstream>
#include <type_traits>
#include <utility>
#include <vector>

bool share::WorkerThreadFunctor::call() { return _functor(); }

share::WorkerThread::WorkerThread(WorkerThreadFunctorUPtr& functor,
                                  unsigned int             usec_delay_if_failed,
                                  unsigned int             max_stop_tries)
    : _functor(std::move(functor))
    , _stop_running(false)
    , _usec_delay_iffailed(usec_delay_if_failed)
    , _maxStopAttempts(max_stop_tries)
{
}

void share::WorkerThread::start()
{
	TLOG(TLVL_INFO) << "WorkerThread: Starting " << _functor->name();
	_stop_running         = false;
	_worker_thread_result = std::async(std::launch::async, &WorkerThread::run, this);
	TLOG(TLVL_INFO) << "WorkerThread: Started " << _functor->name();
}

void share::WorkerThread::stop()
{
	if(_stop_running)
	{
		TLOG(TLVL_INFO) << "WorkerThread: " << _functor->name() << " is not running.";
		TLOG(TLVL_INFO) << "WorkerThread: Stopping " << _functor->name();
		return;
	}

	_stop_running = true;

	auto availableRetryCount =
	    _maxStopAttempts;  // if the thread function is still runing give it another 10 seconds to complete

	bool isDone = _worker_thread_result.wait_for(std::chrono::seconds(1)) == std::future_status::ready;

	while(!isDone && availableRetryCount--)
		isDone = _worker_thread_result.wait_for(std::chrono::seconds(1)) == std::future_status::ready;

	if(!isDone)
	{
		TLOG(TLVL_INFO) << "ERROR! Cannot stop " << _functor->name();
	}
	// throw RuntimeErrorException ( "Unable to stop WorkerThread task:" +  _functor->name());
	_worker_thread_result.get();
	TLOG(TLVL_INFO) << "WorkerThread: " << _functor->name();
}

// uint64_t share::WorkerThread::run() {
void share::WorkerThread::run()
{
	uint64_t iterationCount = 0;
	TLOG(TLVL_INFO) << "WorkerThread: " << _functor->name() << " started running.";
	;

	try
	{
		while(!_stop_running)
		{
			if(_functor->call())
				++iterationCount;
			else
				usleep(_usec_delay_iffailed);
		}
	}
	catch(...)  // NOLINT
	{
		TLOG(TLVL_INFO) << "WorkerThread: "
		                << "Caught exception while running " << _functor->name() << ". Nested exception:Unknown";
	}

	TLOG(TLVL_INFO) << "WorkerThread: " << _functor->name() << " stopped; Iteration count:" << iterationCount;

	_stop_running = true;

	// return iterationCount;
}

// kate: indent-mode cstyle; indent-width 1; replace-tabs on; ;
