/*
 * executor.h
 *
 *  Created on: 2016-6-11
 *      Author: youngwolf
 *		email: mail2tao@163.com
 *		QQ: 676218192
 *		Community on QQ: 198941541
 *
 * the top class
 */

#ifndef _ASCS_EXECUTOR_H_
#define _ASCS_EXECUTOR_H_

#include "config.h"

namespace ascs
{

class forwarder
{
protected:
	template<typename F> inline typename std::decay<F>::type track_async_call(F&& handler) const {return std::forward<F>(handler);}
};

template<typename Tracker> class executor_base : public Tracker
{
protected:
	executor_base(boost::asio::io_context& io_context_) : io_context(io_context_) {}
	virtual ~executor_base() {}

	void set_single_thread() {single_thread = true;}
	bool is_single_thread() const {return single_thread;}

public:
	bool stopped() const {return io_context.stopped();}

	//please don't track these handlers, ascs will do it for you
#if BOOST_ASIO_VERSION < 101100
#define STRAND_QUALIFIER
#define EXECUTE(EXECUTOR, FUN, HANDLER) EXECUTOR.FUN(HANDLER)
#else
#define STRAND_QUALIFIER const
#define EXECUTE(EXECUTOR, FUN, HANDLER) boost::asio::FUN(EXECUTOR, HANDLER)
	template<typename F> void defer(F&& handler) STRAND_QUALIFIER {EXECUTE(io_context, defer, this->track_async_call(std::forward<F>(handler)));}
	template<typename F> void defer_strand(STRAND_QUALIFIER boost::asio::io_context::strand& strand, F&& handler) const
	{
		assert(&io_context == &strand.context());
		single_thread ? defer(std::forward<F>(handler)) : EXECUTE(strand, defer, this->track_async_call(std::forward<F>(handler)));
	}
#endif
	template<typename F> void post(F&& handler) STRAND_QUALIFIER {EXECUTE(io_context, post, this->track_async_call(std::forward<F>(handler)));}
	template<typename F> void dispatch(F&& handler) STRAND_QUALIFIER {EXECUTE(io_context, dispatch, this->track_async_call(std::forward<F>(handler)));}
	template<typename F> void post_strand(STRAND_QUALIFIER boost::asio::io_context::strand& strand, F&& handler) const
	{
		assert(&io_context == &strand.context());
		single_thread ? post(std::forward<F>(handler)) : EXECUTE(strand, post, this->track_async_call(std::forward<F>(handler)));
	}
	template<typename F> void dispatch_strand(STRAND_QUALIFIER boost::asio::io_context::strand& strand, F&& handler) const
	{
		assert(&io_context == &strand.context());
		single_thread ? dispatch(std::forward<F>(handler)) : EXECUTE(strand, dispatch, this->track_async_call(std::forward<F>(handler)));
	}

	unsigned get_io_context_refs() const {return io_context_refs;}
	void add_io_context_refs(unsigned count)
	{
		if (count > 0)
		{
			io_context_refs += count;
			attach_io_context(io_context, count);
		}
	}
	void sub_io_context_refs(unsigned count)
	{
		if (count > 0 && io_context_refs >= count)
		{
			io_context_refs -= count;
			detach_io_context(io_context, count);
		}
	}
	void clear_io_context_refs() {sub_io_context_refs(io_context_refs);}

protected:
	void reset_io_context_refs() {if (0 == io_context_refs) add_io_context_refs(1);}
	virtual void attach_io_context(boost::asio::io_context& io_context, unsigned refs) {}
	virtual void detach_io_context(boost::asio::io_context& io_context, unsigned refs) {}

private:
	boost::asio::io_context& io_context;
	unsigned io_context_refs{1};
	bool single_thread{false};
};
using executor = executor_base<forwarder>;

} //namespace

#endif /* _ASCS_EXECUTOR_H_ */
