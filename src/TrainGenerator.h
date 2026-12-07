#ifndef __RAILWAYJUNCTION_TRAINGENERATOR_H_
#define __RAILWAYJUNCTION_TRAINGENERATOR_H_

#include <omnetpp.h>

using namespace omnetpp;

class TrainGenerator : public cSimpleModule
{
  private:
    cMessage *nextTrainTimer_ = nullptr;
    int lineId_ = -1;
    double meanInterarrivalTime_ = 0.0;
    double interarrivalCov_ = 1.0;
    bool useLognormal_ = false;

    simtime_t sampleInterarrivalTime();
    void scheduleNextTrain();

  protected:
    void initialize() override;
    void handleMessage(cMessage *msg) override;

  public:
    ~TrainGenerator() override;
};

#endif
