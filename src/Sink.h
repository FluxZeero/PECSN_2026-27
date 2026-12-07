#ifndef __RAILWAYJUNCTION_SINK_H_
#define __RAILWAYJUNCTION_SINK_H_

#include <omnetpp.h>

using namespace omnetpp;

class Sink : public cSimpleModule
{
  private:
    simsignal_t responseTimeSignal_;
    simsignal_t responseTimeASignal_;
    simsignal_t responseTimeBSignal_;

  protected:
    void initialize() override;
    void handleMessage(cMessage *msg) override;
};

#endif
