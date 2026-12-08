#ifndef __RAILWAY_JUNCTION_SINK_H_
#define __RAILWAY_JUNCTION_SINK_H_

#include <omnetpp.h>

using namespace omnetpp;

class Sink : public cSimpleModule
{
    private:
        // Signals matching Sink.ned declarations
        simsignal_t responseTimeSignal_;
        simsignal_t responseTimeASignal_;
        simsignal_t responseTimeBSignal_;
        simsignal_t waitingTimeSignal_;
        simsignal_t waitingTimeASignal_;
        simsignal_t waitingTimeBSignal_;
        simsignal_t commutationTimeSignal_;

        // Post-warmup counters for manual throughput scalars in finish()
        long servedTotal_;
        long servedA_;
        long servedB_;

    protected:
        virtual void initialize() override;
        virtual void handleMessage(cMessage *msg) override;
        virtual void finish() override;
};

#endif
