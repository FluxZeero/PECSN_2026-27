#include "RailwayJunction.h"
#include "TrainMsg_m.h"

Define_Module(RailwayJunction);

RailwayJunction::~RailwayJunction()
{
    cancelAndDelete(endTraversalTimer_);
    endTraversalTimer_ = nullptr;

    cancelAndDelete(endSwitchTimer_);
    endSwitchTimer_ = nullptr;

    delete currentTrain_;
    currentTrain_ = nullptr;

    while (!queueA_.isEmpty())
    {
        delete queueA_.pop();
    }
    while (!queueB_.isEmpty())
    {
        delete queueB_.pop();
    }
}

void RailwayJunction::initialize()
{
    batchLimit_ = par("batchLimit");
    switchTime_ = par("switchTime");
    serviceDist_ = par("serviceDist").stdstringValue();
    meanServiceTime_ = par("meanServiceTime").doubleValue();

    if (batchLimit_ < 1)
    {
        throw cRuntimeError("batchLimit must be >= 1 (got %d)", batchLimit_);
    }
    if (switchTime_ < SIMTIME_ZERO)
    {
        throw cRuntimeError("switchTime must be >= 0 (got %s)", switchTime_.str().c_str());
    }
    if (meanServiceTime_ <= 0.0)
    {
        throw cRuntimeError("meanServiceTime must be positive (got %g)", meanServiceTime_);
    }
    if (serviceDist_ != "exponential" && serviceDist_ != "deterministic")
    {
        throw cRuntimeError("Unsupported serviceDist: %s", serviceDist_.c_str());
    }

    queueLenASignal_ = registerSignal("queueLenASignal");
    queueLenBSignal_ = registerSignal("queueLenBSignal");
    junctionBusySignal_ = registerSignal("junctionBusySignal");
    junctionSwitchingSignal_ = registerSignal("junctionSwitchingSignal");
    junctionIdleSignal_ = registerSignal("junctionIdleSignal");
    serviceTimeSignal_ = registerSignal("serviceTimeSignal");

    configuredLine_ = LINE_A;
    state_ = IDLE;
    batchCounter_ = 0;
    currentTrain_ = nullptr;
    cumSwitchTime_ = SIMTIME_ZERO;
    switchStartTime_ = SIMTIME_ZERO;
    switchCount_ = 0;
    arrivedTotal_ = 0;
    departedTotal_ = 0;

    queueA_.setName("queueA");
    queueB_.setName("queueB");

    WATCH(batchCounter_);
    WATCH(switchCount_);

    endTraversalTimer_ = new cMessage("endTraversalTimer");
    endSwitchTimer_ = new cMessage("endSwitchTimer");

    // Emit initial t=0 sample-hold values for timeavg statistics
    emit(queueLenASignal_, 0L);
    emit(queueLenBSignal_, 0L);
    emit(junctionBusySignal_, 0L);
    emit(junctionSwitchingSignal_, 0L);
    emit(junctionIdleSignal_, 1L);
}

simtime_t RailwayJunction::getTotalSwitchTime() const
{
    if (state_ == SWITCHING)
    {
        return cumSwitchTime_ + (simTime() - switchStartTime_);
    }
    return cumSwitchTime_;
}

void RailwayJunction::setState(JunctionState newState)
{
    state_ = newState;
    emit(junctionBusySignal_, (state_ == BUSY) ? 1L : 0L);
    emit(junctionSwitchingSignal_, (state_ == SWITCHING) ? 1L : 0L);
    emit(junctionIdleSignal_, (state_ == IDLE) ? 1L : 0L);
}

simtime_t RailwayJunction::sampleServiceTime()
{
    if (serviceDist_ == "exponential")
    {
        return SimTime(exponential(meanServiceTime_, 0));
    }
    else if (serviceDist_ == "deterministic")
    {
        return SimTime(meanServiceTime_);
    }

    throw cRuntimeError("Unsupported serviceDist: %s", serviceDist_.c_str());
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
    else if (!msg->isSelfMessage())
    {
        TrainMsg *train = check_and_cast<TrainMsg *>(msg);
        handleTrainArrival(train, msg->getArrivalGate());
    }
    else
    {
        throw cRuntimeError("RailwayJunction received unexpected self-message: %s", msg->getName());
    }
}

void RailwayJunction::handleTrainArrival(TrainMsg *train, cGate *arrivalGate)
{
    // Snapshot cumulative switch time so commutationTime can be computed on service start
    train->setCommutationTime(getTotalSwitchTime());

    if (arrivalGate->isName("inA"))
    {
        queueA_.insert(train);
        emit(queueLenASignal_, static_cast<long>(queueA_.getLength()));
    }
    else if (arrivalGate->isName("inB"))
    {
        queueB_.insert(train);
        emit(queueLenBSignal_, static_cast<long>(queueB_.getLength()));
    }
    else
    {
        delete train;
        throw cRuntimeError("RailwayJunction received message on unexpected gate: %s", arrivalGate->getName());
    }

    arrivedTotal_++;

    // Trigger decision only if junction is currently IDLE (non-preemptive)
    if (state_ == IDLE)
    {
        decideNextAction();
    }
}

void RailwayJunction::handleTraversalEnd()
{
    if (state_ != BUSY || currentTrain_ == nullptr)
    {
        throw cRuntimeError("endTraversalTimer fired in invalid state (%d)", state_);
    }

    send(currentTrain_, "out");
    currentTrain_ = nullptr;
    departedTotal_++;

    decideNextAction();
}

void RailwayJunction::handleSwitchEnd()
{
    if (state_ != SWITCHING)
    {
        throw cRuntimeError("endSwitchTimer fired in invalid state (%d)", state_);
    }

    cumSwitchTime_ += (simTime() - switchStartTime_);
    switchStartTime_ = simTime();
    configuredLine_ = (configuredLine_ == LINE_A) ? LINE_B : LINE_A;
    batchCounter_ = 0; // Reset ONLY on switch completion

    EV_INFO << "Junction switch completed at t=" << simTime() << "s"
            << " -> active line is now " << (configuredLine_ == LINE_A ? "A" : "B") << endl;

    decideNextAction();
}

void RailwayJunction::decideNextAction()
{
    cQueue &activeQueue = (configuredLine_ == LINE_A) ? queueA_ : queueB_;
    cQueue &otherQueue = (configuredLine_ == LINE_A) ? queueB_ : queueA_;

    if (activeQueue.isEmpty() && otherQueue.isEmpty())
    {
        // Rule 1: both queues empty -> go IDLE (keep batchCounter_ unchanged)
        setState(IDLE);
    }
    else if (!activeQueue.isEmpty() && otherQueue.isEmpty())
    {
        // Rule 2: only active queue non-empty -> keep serving even if batchCounter_ >= K
        startService();
    }
    else if (activeQueue.isEmpty() && !otherQueue.isEmpty())
    {
        // Rule 3: active queue empty, other non-empty -> switch immediately
        startSwitch();
    }
    else
    {
        // Rule 4: both queues non-empty -> switch only if batchCounter_ reached K
        if (batchCounter_ < batchLimit_)
        {
            startService();
        }
        else
        {
            startSwitch();
        }
    }
}

void RailwayJunction::startService()
{
    cQueue &activeQueue = (configuredLine_ == LINE_A) ? queueA_ : queueB_;
    TrainMsg *train = check_and_cast<TrainMsg *>(activeQueue.pop());

    if (configuredLine_ == LINE_A)
    {
        emit(queueLenASignal_, static_cast<long>(queueA_.getLength()));
    }
    else
    {
        emit(queueLenBSignal_, static_cast<long>(queueB_.getLength()));
    }

    train->setCommutationTime(getTotalSwitchTime() - train->getCommutationTime());
    train->setServiceStartTime(simTime());

    currentTrain_ = train;
    batchCounter_++;
    setState(BUSY);

    simtime_t serviceDuration = sampleServiceTime();
    emit(serviceTimeSignal_, serviceDuration);
    scheduleAt(simTime() + serviceDuration, endTraversalTimer_);

    EV_INFO << "Junction serving train #" << train->getTrainId()
            << " (Line " << (configuredLine_ == LINE_A ? "A" : "B") << ")"
            << " at t=" << simTime() << "s"
            << " | S=" << serviceDuration << "s"
            << ", batch=" << batchCounter_ << "/" << batchLimit_ << endl;
}

void RailwayJunction::startSwitch()
{
    setState(SWITCHING);
    switchStartTime_ = simTime();

    if (simTime() >= getSimulation()->getWarmupPeriod())
    {
        switchCount_++;
    }

    scheduleAt(simTime() + switchTime_, endSwitchTimer_);

    EV_INFO << "Junction starting switch from Line "
            << (configuredLine_ == LINE_A ? "A" : "B")
            << " at t=" << simTime() << "s"
            << " (D=" << switchTime_ << "s)" << endl;
}

void RailwayJunction::finish()
{
    long inJunction = static_cast<long>(queueA_.getLength() + queueB_.getLength())
                      + (currentTrain_ != nullptr ? 1L : 0L);
    if (arrivedTotal_ != departedTotal_ + inJunction)
    {
        throw cRuntimeError("Train conservation invariant violated: arrived=%ld, departed=%ld, inJunction=%ld",
                            arrivedTotal_, departedTotal_, inJunction);
    }

    double activeTime = (simTime() - getSimulation()->getWarmupPeriod()).dbl();
    if (activeTime > 0.0)
    {
        recordScalar("switchRate", switchCount_ / activeTime);
    }

    recordScalar("switchCount", switchCount_);
}
