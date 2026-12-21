#ifndef __RAILWAY_JUNCTION_RAILWAYJUNCTION_H_
#define __RAILWAY_JUNCTION_RAILWAYJUNCTION_H_

#include <string>
#include <omnetpp.h>

using namespace omnetpp;

class TrainMsg;

class RailwayJunction : public cSimpleModule
{
    private:
        enum Line
        {
            LINE_A = 0,
            LINE_B = 1
        };

        enum JunctionState
        {
            IDLE,
            BUSY,
            SWITCHING
        };

        // Parameters from NED
        int batchLimit_;                       // Max consecutive trains (K) before switching
        simtime_t switchTime_;                 // Constant switchover delay (D)
        std::string serviceDist_;              // Traversal time distribution ("exponential" or "deterministic")
        double meanServiceTime_;               // Mean traversal time in seconds (1/mu)

        // Signals matching RailwayJunction.ned
        simsignal_t queueLenASignal_;
        simsignal_t queueLenBSignal_;
        simsignal_t junctionBusySignal_;
        simsignal_t junctionSwitchingSignal_;
        simsignal_t junctionIdleSignal_;
        simsignal_t serviceTimeSignal_;

        // RTC state and queues
        cQueue queueA_;                        // FIFO queue for Line A
        cQueue queueB_;                        // FIFO queue for Line B
        Line configuredLine_;                  // Currently active line (starts on Line A)
        JunctionState state_;                  // Current junction state
        int batchCounter_;                     // Consecutive trains served; 
        TrainMsg *currentTrain_ = nullptr;     // Train currently crossing the junction (nullptr if not BUSY)

        // Self-message timers
        cMessage *endTraversalTimer_ = nullptr; // Signals end of train crossing (S)
        cMessage *endSwitchTimer_ = nullptr;    // Signals end of switch (D)

        // Switch time tracking & counter
        simtime_t cumSwitchTime_;              // Total time spent in completed switches
        simtime_t switchStartTime_;            // Start time of the current switch
        long switchCount_;                     // Number of switches (for switchRate in finish())
        long arrivedTotal_;                    // Total trains arrived (for conservation invariant check)
        long departedTotal_;                   // Total trains departed (for conservation invariant check)

        simtime_t sampleServiceTime();
        simtime_t getTotalSwitchTime() const;
        void setState(JunctionState newState);

        void handleTrainArrival(TrainMsg *train, cGate *arrivalGate);
        void handleTraversalEnd();
        void handleSwitchEnd();

        void decideNextAction();
        void startService();
        void startSwitch();

    protected:
        virtual void initialize() override;
        virtual void handleMessage(cMessage *msg) override;
        virtual void finish() override;

    public:
        virtual ~RailwayJunction();
};

#endif
