#ifndef __RAILWAY_JUNCTION_TRAINGENERATOR_H_
#define __RAILWAY_JUNCTION_TRAINGENERATOR_H_

#include <string>
#include <vector>
#include <omnetpp.h>

using namespace omnetpp;

class TrainGenerator : public cSimpleModule
{
    private:
        int lineId_;                      // 0 = Line A, 1 = Line B
        bool enabled_;                    // Enables or disables train generation
        std::string interArrivalDist_;    // "exponential", "lognormal", or "deterministic"
        double meanInterArrival_;         // Mean inter-arrival time in seconds (1/lambda)
        double cov_;                      // Coefficient of variation for lognormal arrivals
        double lognormM_;                 // (m) Mean of ln(X) for OMNeT++ lognormal(m, w)
        double lognormW_;                 // (w) Stddev of ln(X) for OMNeT++ lognormal(m, w)
        std::vector<simtime_t> explicitArrivals_; // Explicit arrival schedule (if arrivalTimes is set)
        size_t explicitIdx_ = 0;          // Current index in explicitArrivals_
        long nextTrainId_;                // Progressive per-line train ID
        simsignal_t interArrivalTimeSignal_;   // Emits sampled inter-arrival times for generator verification
        cMessage *nextTrainTimer_ = nullptr;   // Self-message triggering next arrival

        simtime_t sampleInterArrival();
        void sendTrain();

    protected:
        virtual void initialize() override;
        virtual void handleMessage(cMessage *msg) override;

    public:
        virtual ~TrainGenerator();
};

#endif
