#ifndef __RAILWAYJUNCTION_RAILWAYJUNCTION_H_
#define __RAILWAYJUNCTION_RAILWAYJUNCTION_H_

#include <omnetpp.h>

using namespace omnetpp;

class RailwayJunction : public cSimpleModule
{
  private:
    enum class Line
    {
        A,
        B
    };

    enum class JunctionState
    {
        IDLE,
        BUSY,
        SWITCHING
    };

    cQueue queueA_{"queueA"};
    cQueue queueB_{"queueB"};
    cMessage *endTraversalTimer_ = nullptr;
    cMessage *endSwitchTimer_ = nullptr;
    cMessage *currentTrain_ = nullptr;

    Line configuredLine_ = Line::A;
    JunctionState state_ = JunctionState::IDLE;
    int batchCounter_ = 0;
    int batchLimit_ = 0;
    double meanServiceTime_ = 0.0;
    simtime_t switchTime_ = SIMTIME_ZERO;

    simsignal_t queueLenASignal_;
    simsignal_t queueLenBSignal_;
    simsignal_t junctionIdleSignal_;
    simsignal_t junctionBusySignal_;
    simsignal_t junctionSwitchingSignal_;

    cQueue& activeQueue();
    cQueue& otherQueue();
    void handleTrainArrival(cMessage *msg);
    void handleTraversalEnd();
    void handleSwitchEnd();
    void decideNextAction();
    void startTraversal();
    void startSwitch();
    void emitQueueLengths();
    void emitJunctionState();

  protected:
    void initialize() override;
    void handleMessage(cMessage *msg) override;

  public:
    ~RailwayJunction() override;
};

#endif
