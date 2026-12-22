#include "TrainGenerator.h"
#include "TrainMsg_m.h"
#include <cmath>

Define_Module(TrainGenerator);

TrainGenerator::~TrainGenerator()
{
    cancelAndDelete(nextTrainTimer_);
    nextTrainTimer_ = nullptr;
}

void TrainGenerator::initialize()
{
    lineId_ = par("lineId");
    enabled_ = par("enabled");
    interArrivalDist_ = par("interArrivalDist").stdstringValue();
    meanInterArrival_ = par("meanInterArrival").doubleValue();
    cov_ = par("cov").doubleValue();
    simtime_t startOffset = par("startOffset");
    std::string arrivalTimesStr = par("arrivalTimes").stdstringValue();
    nextTrainId_ = 1;
    explicitArrivals_.clear();
    explicitIdx_ = 0;
    interArrivalTimeSignal_ = registerSignal("interArrivalTimeSignal");

    if (lineId_ != 0 && lineId_ != 1)
    {
        throw cRuntimeError("lineId must be 0 (Line A) or 1 (Line B) (got %d)", lineId_);
    }
    if (meanInterArrival_ <= 0.0)
    {
        throw cRuntimeError("meanInterArrival must be positive (got %g)", meanInterArrival_);
    }
    if (startOffset < SIMTIME_ZERO)
    {
        throw cRuntimeError("startOffset must be >= 0 (got %s)", startOffset.str().c_str());
    }

    if (interArrivalDist_ == "lognormal")
    {
        if (cov_ <= 0.0)
        {
            throw cRuntimeError("cov must be positive for lognormal distribution (got %g)", cov_);
        }
        // Convert target mean and CoV into log-space parameters (m, w)
        lognormW_ = std::sqrt(std::log(1.0 + cov_ * cov_));
        lognormM_ = std::log(meanInterArrival_) - 0.5 * lognormW_ * lognormW_;
    }
    else if (interArrivalDist_ != "exponential" && interArrivalDist_ != "deterministic")
    {
        throw cRuntimeError("Unsupported interArrivalDist: %s", interArrivalDist_.c_str());
    }

    if (!enabled_)
    {
        EV_INFO << "TrainGenerator (line " << lineId_ << ") disabled." << endl;
        return;
    }

    if (!arrivalTimesStr.empty())
    {
        std::vector<double> rawTimes = cStringTokenizer(arrivalTimesStr.c_str(), " ,;").asDoubleVector();
        simtime_t prev = SIMTIME_ZERO;
        for (size_t i = 0; i < rawTimes.size(); ++i)
        {
            simtime_t t = SimTime(rawTimes[i]);
            if (t < SIMTIME_ZERO || (i > 0 && t < prev))
            {
                throw cRuntimeError("arrivalTimes must be non-negative and non-decreasing (got %g)", rawTimes[i]);
            }
            explicitArrivals_.push_back(t);
            prev = t;
        }
        if (explicitArrivals_.empty())
        {
            return;
        }
        nextTrainTimer_ = new cMessage("nextTrainTimer");
        scheduleAt(explicitArrivals_[explicitIdx_++], nextTrainTimer_);
        return;
    }

    nextTrainTimer_ = new cMessage("nextTrainTimer");
    simtime_t firstArrival = (startOffset > SIMTIME_ZERO)
        ? simTime() + startOffset
        : simTime() + sampleInterArrival();
    scheduleAt(firstArrival, nextTrainTimer_);
}

simtime_t TrainGenerator::sampleInterArrival()
{
    simtime_t dt;
    if (interArrivalDist_ == "exponential")
    {
        dt = SimTime(exponential(meanInterArrival_, 0));
    }
    else if (interArrivalDist_ == "lognormal")
    {
        dt = SimTime(lognormal(lognormM_, lognormW_, 0));
    }
    else if (interArrivalDist_ == "deterministic")
    {
        dt = SimTime(meanInterArrival_);
    }
    else
    {
        throw cRuntimeError("Unsupported interArrivalDist: %s", interArrivalDist_.c_str());
    }

    emit(interArrivalTimeSignal_, dt);
    return dt;
}

void TrainGenerator::sendTrain()
{
    TrainMsg *train = new TrainMsg("train");
    train->setLineId(lineId_);
    train->setTrainId(nextTrainId_++);
    train->setArrivalTime(simTime());
    train->setServiceStartTime(SIMTIME_ZERO);
    train->setCommutationTime(SIMTIME_ZERO);

    EV_INFO << "Line " << (lineId_ == 0 ? "A" : "B")
            << " generated train #" << train->getTrainId()
            << " at t=" << simTime() << "s" << endl;

    send(train, "out");
}

void TrainGenerator::handleMessage(cMessage *msg)
{
    if (msg == nextTrainTimer_)
    {
        sendTrain();
        if (!explicitArrivals_.empty())
        {
            if (explicitIdx_ < explicitArrivals_.size())
            {
                scheduleAt(explicitArrivals_[explicitIdx_++], nextTrainTimer_);
            }
        }
        else
        {
            scheduleAt(simTime() + sampleInterArrival(), nextTrainTimer_);
        }
    }
    else
    {
        throw cRuntimeError("TrainGenerator received unexpected message: %s", msg->getName());
    }
}
