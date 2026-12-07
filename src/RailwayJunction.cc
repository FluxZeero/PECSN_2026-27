#include "RailwayJunction.h"
#include "TrainMsg_m.h"

Define_Module(RailwayJunction);

RailwayJunction::~RailwayJunction()
{
    cancelAndDelete(endTraversalTimer_);
    cancelAndDelete(endSwitchTimer_);
    delete currentTrain_;

    while (!queueA_.isEmpty())
        delete queueA_.pop();
    while (!queueB_.isEmpty())
        delete queueB_.pop();
}

void RailwayJunction::initialize()
{
    batchLimit_ = par("batchLimit").intValue();
    meanServiceTime_ = par("meanServiceTime").doubleValue();
    switchTime_ = par("switchTime");

    if (batchLimit_ < 1)
        throw cRuntimeError("batchLimit must be at least 1");
    if (meanServiceTime_ <= 0.0)
        throw cRuntimeError("meanServiceTime must be positive");
    if (switchTime_ < SIMTIME_ZERO)
        throw cRuntimeError("switchTime must not be negative");

    queueLenASignal_ = registerSignal("queueLenASignal");
    queueLenBSignal_ = registerSignal("queueLenBSignal");
    junctionIdleSignal_ = registerSignal("junctionIdleSignal");
    junctionBusySignal_ = registerSignal("junctionBusySignal");
    junctionSwitchingSignal_ = registerSignal("junctionSwitchingSignal");

    endTraversalTimer_ = new cMessage("endTraversalTimer");
    endSwitchTimer_ = new cMessage("endSwitchTimer");

    emitQueueLengths();
    emitJunctionState();
}

void RailwayJunction::handleMessage(cMessage *msg)
{
    if (msg == endTraversalTimer_)
    {
        handleTraversalEnd();
    }
    else if (msg == endSwitchTimer_)
    {
        handleSwitchEnd();
    }
    else if (msg->getArrivalGate() == gate("inA") || msg->getArrivalGate() == gate("inB"))
    {
        handleTrainArrival(msg);
    }
    else
    {
        throw cRuntimeError("Unexpected message: %s", msg->getName());
    }
}

cQueue& RailwayJunction::activeQueue()
{
    return configuredLine_ == Line::A ? queueA_ : queueB_;
}

cQueue& RailwayJunction::otherQueue()
{
    return configuredLine_ == Line::A ? queueB_ : queueA_;
}

void RailwayJunction::handleTrainArrival(cMessage *msg)
{
    const cGate *arrivalGate = msg->getArrivalGate();
    if (arrivalGate == gate("inA"))
        queueA_.insert(msg);
    else if (arrivalGate == gate("inB"))
        queueB_.insert(msg);
    else
        throw cRuntimeError("Train arrived through an unexpected gate");

    emitQueueLengths();

    if (state_ == JunctionState::IDLE)
        decideNextAction();
}

void RailwayJunction::handleTraversalEnd()
{
    if (state_ != JunctionState::BUSY || currentTrain_ == nullptr)
        throw cRuntimeError("Traversal timer fired while junction was not BUSY");

    cMessage *completedTrain = currentTrain_;
    currentTrain_ = nullptr;
    state_ = JunctionState::IDLE;
    emitJunctionState();
    send(completedTrain, "out");
    decideNextAction();
}

void RailwayJunction::handleSwitchEnd()
{
    if (state_ != JunctionState::SWITCHING)
        throw cRuntimeError("Switch timer fired while junction was not SWITCHING");

    configuredLine_ = configuredLine_ == Line::A ? Line::B : Line::A;
    batchCounter_ = 0;
    state_ = JunctionState::IDLE;
    emitJunctionState();
    decideNextAction();
}

void RailwayJunction::decideNextAction()
{
    if (state_ != JunctionState::IDLE)
        throw cRuntimeError("RTC decision requested while junction was not IDLE");

    if (activeQueue().isEmpty() && otherQueue().isEmpty())
        return;

    if (activeQueue().isEmpty())
    {
        startSwitch();
        return;
    }

    if (!otherQueue().isEmpty() && batchCounter_ >= batchLimit_)
    {
        startSwitch();
        return;
    }

    startTraversal();
}

void RailwayJunction::startTraversal()
{
    if (state_ != JunctionState::IDLE || currentTrain_ != nullptr || activeQueue().isEmpty())
        throw cRuntimeError("Invalid state while starting traversal");

    currentTrain_ = check_and_cast<cMessage *>(activeQueue().pop());
    ++batchCounter_;
    state_ = JunctionState::BUSY;
    emitQueueLengths();
    emitJunctionState();
    scheduleAt(simTime() + exponential(meanServiceTime_, 0), endTraversalTimer_);
}

void RailwayJunction::startSwitch()
{
    if (state_ != JunctionState::IDLE)
        throw cRuntimeError("Invalid state while starting switch");

    state_ = JunctionState::SWITCHING;
    emitJunctionState();
    scheduleAt(simTime() + switchTime_, endSwitchTimer_);
}

void RailwayJunction::emitQueueLengths()
{
    emit(queueLenASignal_, static_cast<long>(queueA_.getLength()));
    emit(queueLenBSignal_, static_cast<long>(queueB_.getLength()));
}

void RailwayJunction::emitJunctionState()
{
    emit(junctionIdleSignal_, state_ == JunctionState::IDLE ? 1L : 0L);
    emit(junctionBusySignal_, state_ == JunctionState::BUSY ? 1L : 0L);
    emit(junctionSwitchingSignal_, state_ == JunctionState::SWITCHING ? 1L : 0L);
}
