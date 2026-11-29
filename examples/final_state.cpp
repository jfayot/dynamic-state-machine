#include <cassert>

#include "dsm/dsm.hpp"

struct Finish : dsm::Event<Finish> {};

struct Workflow : dsm::StateMachine<Workflow> {};
struct Running : dsm::State<Running, Workflow> {};
struct Done : dsm::FinalState<Done, Workflow> {};

int main()
{
    Workflow workflow;
    workflow.addState<Running, dsm::Entry>();
    workflow.addState<Done>();
    workflow.addTransition<Running, Finish, Done>();

    workflow.start();
    assert(!workflow.completed());

    workflow.processEvent(Finish{});
    assert(workflow.completed());
    assert(workflow.checkStates<Done>());

    workflow.stop();
}
