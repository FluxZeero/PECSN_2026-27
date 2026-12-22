#include "Sink.h"
#include "TrainMsg_m.h"

Define_Module(Sink);

void Sink::initialize()
{
    responseTimeSignal_ = registerSignal("responseTimeSignal");
    responseTimeASignal_ = registerSignal("responseTimeASignal");
    responseTimeBSignal_ = registerSignal("responseTimeBSignal");
    waitingTimeSignal_ = registerSignal("waitingTimeSignal");
    waitingTimeASignal_ = registerSignal("waitingTimeASignal");
    waitingTimeBSignal_ = registerSignal("waitingTimeBSignal");
    commutationTimeSignal_ = registerSignal("commutationTimeSignal");

    servedTotal_ = 0;
    servedA_ = 0;
    servedB_ = 0;
}

void Sink::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage())
    {
        throw cRuntimeError("Sink received unexpected self-message: %s", msg->getName());
    }

    TrainMsg *train = check_and_cast<TrainMsg *>(msg);

    simtime_t responseTime = simTime() - train->getArrivalTime();
    simtime_t waitingTime = train->getServiceStartTime() - train->getArrivalTime();
    simtime_t commutationTime = train->getCommutationTime();

    if (waitingTime < SIMTIME_ZERO || commutationTime < SIMTIME_ZERO ||
        commutationTime > waitingTime || responseTime < waitingTime)
    {
        int badLine = train->getLineId();
        long badId = train->getTrainId();
        delete train;
        throw cRuntimeError("Timing invariant violated for train #%ld (line %d): R=%s, W=%s, C=%s",
                            badId, badLine, responseTime.str().c_str(),
                            waitingTime.str().c_str(), commutationTime.str().c_str());
    }

    emit(responseTimeSignal_, responseTime);
    emit(waitingTimeSignal_, waitingTime);
    emit(commutationTimeSignal_, commutationTime);

    // Manual warmup filter (recordScalar in finish() is not auto-filtered by OMNeT++)
    bool postWarmup = (simTime() >= getSimulation()->getWarmupPeriod());

    if (train->getLineId() == 0)
    {
        emit(responseTimeASignal_, responseTime);
        emit(waitingTimeASignal_, waitingTime);
        if (postWarmup)
        {
            servedA_++;
        }
    }
    else if (train->getLineId() == 1)
    {
        emit(responseTimeBSignal_, responseTime);
        emit(waitingTimeBSignal_, waitingTime);
        if (postWarmup)
        {
            servedB_++;
        }
    }
    else
    {
        int badLineId = train->getLineId();
        delete train;
        throw cRuntimeError("Sink received train with invalid lineId: %d", badLineId);
    }

    if (postWarmup)
    {
        servedTotal_++;
    }

    EV_INFO << "Sink: train #" << train->getTrainId()
            << " (Line " << (train->getLineId() == 0 ? "A" : "B") << ")"
            << " exited at t=" << simTime() << "s"
            << " | R=" << responseTime << "s"
            << ", W=" << waitingTime << "s"
            << ", C=" << commutationTime << "s" << endl;

    delete train;
}

void Sink::finish()
{
    double activeTime = (simTime() - getSimulation()->getWarmupPeriod()).dbl();
    if (activeTime > 0.0)
    {
        recordScalar("throughputTotal", servedTotal_ / activeTime);
        recordScalar("throughputA", servedA_ / activeTime);
        recordScalar("throughputB", servedB_ / activeTime);
    }

    recordScalar("servedTrainsTotal", servedTotal_);
    recordScalar("servedTrainsA", servedA_);
    recordScalar("servedTrainsB", servedB_);
}
