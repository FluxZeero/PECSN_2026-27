#include "Sink.h"
#include "TrainMsg_m.h"

Define_Module(Sink);

void Sink::initialize()
{
    responseTimeSignal_ = registerSignal("responseTimeSignal");
    responseTimeASignal_ = registerSignal("responseTimeASignal");
    responseTimeBSignal_ = registerSignal("responseTimeBSignal");
}

void Sink::handleMessage(cMessage *msg)
{
    auto *train = check_and_cast<TrainMsg *>(msg);
    const simtime_t responseTime = simTime() - train->getArrivalTime();

    emit(responseTimeSignal_, responseTime);
    if (train->getLineId() == 0)
        emit(responseTimeASignal_, responseTime);
    else if (train->getLineId() == 1)
        emit(responseTimeBSignal_, responseTime);
    else
        throw cRuntimeError("Train has an invalid lineId: %d", train->getLineId());

    delete train;
}
