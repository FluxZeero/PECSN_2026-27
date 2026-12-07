package railway_junction;

simple Sink
{
    parameters:
        // Total time in system per train: R = W + S (arrival -> exit)
        @signal[responseTimeSignal](type=simtime_t);
        @statistic[responseTime](title="Total system traversal time"; source="responseTimeSignal"; unit=s; record=mean,stats,histogram,vector);

        @signal[responseTimeASignal](type=simtime_t);
        @statistic[responseTimeA](title="Line A system traversal time"; source="responseTimeASignal"; unit=s; record=mean,stats,histogram,vector);

        @signal[responseTimeBSignal](type=simtime_t);
        @statistic[responseTimeB](title="Line B system traversal time"; source="responseTimeBSignal"; unit=s; record=mean,stats,histogram,vector);

        // Queue waiting time per train: W = serviceStartTime - arrivalTime
        @signal[waitingTimeSignal](type=simtime_t);
        @statistic[waitingTime](title="Total waiting time"; source="waitingTimeSignal"; unit=s; record=mean,stats,vector);

        @signal[waitingTimeASignal](type=simtime_t);
        @statistic[waitingTimeA](title="Line A waiting time"; source="waitingTimeASignal"; unit=s; record=mean,stats,vector);

        @signal[waitingTimeBSignal](type=simtime_t);
        @statistic[waitingTimeB](title="Line B waiting time"; source="waitingTimeBSignal"; unit=s; record=mean,stats,vector);

        // Portion of waiting time spent during junction switchovers (D)
        @signal[commutationTimeSignal](type=simtime_t);
        @statistic[commutationTime](title="Waiting time due to switching"; source="commutationTimeSignal"; unit=s; record=mean,stats,vector);

        @display("i=block/sink"); // Icon in Qtenv GUI

    gates:
        input in;	// Input gate receiving TrainMsg exiting the junction
}
