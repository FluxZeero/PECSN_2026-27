package railwayjunction;

simple Sink
{
    parameters:
        @class(Sink);
        @signal[responseTimeSignal](type=simtime_t);
        @signal[responseTimeASignal](type=simtime_t);
        @signal[responseTimeBSignal](type=simtime_t);

        @statistic[responseTime](title="Response time"; source=responseTimeSignal;
            unit=s; record=mean,stats,histogram);
        @statistic[responseTimeA](title="Line A response time"; source=responseTimeASignal;
            unit=s; record=mean,stats,histogram);
        @statistic[responseTimeB](title="Line B response time"; source=responseTimeBSignal;
            unit=s; record=mean,stats,histogram);
    gates:
        input in;
}
