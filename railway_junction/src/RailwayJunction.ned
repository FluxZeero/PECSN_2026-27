package railway_junction;

simple RailwayJunction
{
    parameters:
        int batchLimit = default(5);                                                      // Max consecutive trains (K) served on a line before switching
        double switchTime @unit(s) = default(10s);                                        // Constant commutation delay (D)
        string serviceDist @enum("exponential","deterministic") = default("exponential"); // Traversal time distribution (S)
        double meanServiceTime @unit(s) = default(10s);                                   // Mean traversal time (1/mu)

        // Queue length signals (sample-hold for exact time-average E[N_q])
        @signal[queueLenASignal](type=long);
        @statistic[queueLenA](title="Line A queue length"; source="queueLenASignal"; record=timeavg,max,vector; interpolationmode=sample-hold);

        @signal[queueLenBSignal](type=long);
        @statistic[queueLenB](title="Line B queue length"; source="queueLenBSignal"; record=timeavg,max,vector; interpolationmode=sample-hold);

        // Junction state signals (0 or 1, timeavg gives fraction of time in each state)
        @signal[junctionBusySignal](type=long);
        @statistic[junctionBusy](title="Junction busy state"; source="junctionBusySignal"; record=timeavg,vector; interpolationmode=sample-hold);

        @signal[junctionSwitchingSignal](type=long);
        @statistic[junctionSwitching](title="Junction switching overhead"; source="junctionSwitchingSignal"; record=timeavg,vector; interpolationmode=sample-hold);

        @signal[junctionIdleSignal](type=long);
        @statistic[junctionIdle](title="Junction idle state"; source="junctionIdleSignal"; record=timeavg,vector; interpolationmode=sample-hold);

        @signal[serviceTimeSignal](type=simtime_t);
        @statistic[serviceTime](title="Junction traversal service time"; source="serviceTimeSignal"; unit=s; record=mean,stats,vector);

        @display("i=block/routing");  // Icon in GUI

    gates:
        input inA;	 // Input from Line A generator
        input inB;   // Input from Line B generator
        output out;  // Output to Sink after traversal
}
