#ifndef PORTAL_H
#define PORTAL_H

#include "../planner/plan_node.h"
#include "executor.hpp"

namespace portal
{

	/*
	* PortalState — lifecycle of a Portal.
	*
	*   READY   → after Start(), before any Run()
	*   RUNNING → after at least one Run(), more data may remain
	*   DONE    → after Run() returns no more data, or after Close()
	*/
	enum class PortalState
	{
		READY, RUNNING, DONE
	};

	/*
	* Portal — PostgreSQL-inspired execution state holder.
	*
	* Decouples query execution from CLI/client code:
	*   - Holds ownership of the planned query
	*   - Provides a Start() / Run() / Close() lifecycle
	*   - Run() fills a QueryResult; caller decides how to display it
	*
	* For the MVP, Run() always executes the full query in one call.
	* In the future, it could support incremental / cursor-based fetching.
	*/
	class Portal {
		public:
			Portal();

			Portal(const Portal&) = delete;
			Portal& operator=(const Portal&) = delete;
			Portal(Portal&&) = default;
			Portal& operator=(Portal&&) = default;

			/*
			* Start — take ownership of a plan and prepare for execution.
			* Must be called before Run().
			*/
			void Start(unique_ptr<planner::AbstractPlanNode> plan);

			/*
			* Run — execute the plan and return results.
			*
			* Returns true if more results could be available
			* (future cursor support). Currently always returns false
			* after filling the result, meaning DONE.
			*
			* Throws runtime_error on execution errors.
			*/
			bool Run(executar::Executor& executor, executar::QueryResult& result);

			/*
			* Close — release resources and mark as DONE.
			* Safe to call multiple times.
			*/
			void Close();

			PortalState GetState() const
			{
				return state_;
			}

		private:
			PortalState										state_;
			unique_ptr<planner::AbstractPlanNode>			plan_;
	};
}

#endif
