package railway_junction;

simple TrainGenerator
{
    parameters:
        int lineId;   					// Line identifier (0 = Line A, 1 = Line B)
        bool enabled = default(true);   // Enable/disable train generation (useful for single-line tests)
        string interArrivalDist @enum("exponential","lognormal", "deterministic") = default("exponential");  // Inter-arrival distribution
        double meanInterArrival @unit(s) = default(25s);  // Mean time between consecutive arrivals (1/lambda)
        double cov = default(1.0);	   	// Coefficient of variation (used only for lognormal)
        double startOffset @unit(s) = default(0s);        // Optional delay for the first arrival (0s = sample from distribution)
        string arrivalTimes = default("");                // Optional explicit arrival timestamps in seconds (e.g. "0, 5, 10, 11") for deterministic V&V

        @signal[interArrivalTimeSignal](type=simtime_t);
        @statistic[interArrivalTime](title="Generated inter-arrival time"; source="interArrivalTimeSignal"; unit=s; record=mean,stats,vector);

        @display("i=block/source");    	// Icon in GUI

    gates:
        output out;  // Output gate sending TrainMsg to the junction
}
