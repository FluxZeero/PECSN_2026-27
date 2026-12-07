#include "TrainGenerator.h"
#include "TrainMsg_m.h"

#include <cmath>
#include <string>

Define_Module(TrainGenerator);

TrainGenerator::~TrainGenerator()
{
    cancelAndDelete(nextTrainTimer_);
}

void TrainGenerator::initialize()
{
    lineId_ = par("lineId").intValue();
    meanInterarrivalTime_ = par("meanInterarrivalTime").doubleValue();
    interarrivalCov_ = par("interarrivalCov").doubleValue();
    const std::string distribution = par("arrivalDistribution").stdstringValue();

    if (lineId_ != 0 && lineId_ != 1)
        throw cRuntimeError("lineId must be 0 (A) or 1 (B)");
    if (meanInterarrivalTime_ <= 0.0)
        throw cRuntimeError("meanInterarrivalTime must be positive");
    if (interarrivalCov_ < 0.0)
        throw cRuntimeError("interarrivalCov must not be negative");

    if (distribution == "exponential")
        useLognormal_ = false;
    else if (distribution == "lognormal")
        useLognormal_ = true;
    else
        throw cRuntimeError("Unsupported arrivalDistribution: %s", distribution.c_str());

    nextTrainTimer_ = new cMessage("nextTrainTimer");
    scheduleNextTrain();
}

void TrainGenerator::handleMessage(cMessage *msg)
{
    if (msg == nextTrainTimer_)
    {
        auto *train = new TrainMsg("train");
        train->setLineId(lineId_);
        train->setArrivalTime(simTime());
        send(train, "out");
        scheduleNextTrain();
    }
    else
    {
        throw cRuntimeError("Unexpected message: %s", msg->getName());
    }
}

simtime_t TrainGenerator::sampleInterarrivalTime()
{
    double sample = 0.0;
    if (useLognormal_)
    {
        const double logStdDev = std::sqrt(std::log(1.0 + interarrivalCov_ * interarrivalCov_));
        const double logMean = std::log(meanInterarrivalTime_) - 0.5 * logStdDev * logStdDev;
        sample = lognormal(logMean, logStdDev, 0);
    }
    else
    {
        sample = exponential(meanInterarrivalTime_, 0);
    }

    const simtime_t interarrivalTime = SimTime(sample);
    if (interarrivalTime <= SIMTIME_ZERO)
        throw cRuntimeError("Sampled interarrival time must be positive");

    return interarrivalTime;
}

void TrainGenerator::scheduleNextTrain()
{
    scheduleAt(simTime() + sampleInterarrivalTime(), nextTrainTimer_);
}
