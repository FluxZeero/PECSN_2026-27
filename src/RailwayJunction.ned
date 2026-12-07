package railwayjunction;

simple RailwayJunction
{
    parameters:
        int batchLimit;
        double meanServiceTime @unit(s);
        double switchTime @unit(s);
        @class(RailwayJunction);

        @signal[queueLenASignal](type=long);
        @signal[queueLenBSignal](type=long);
        @signal[junctionIdleSignal](type=long);
        @signal[junctionBusySignal](type=long);
        @signal[junctionSwitchingSignal](type=long);

        @statistic[queueLenA](title="Queue A length"; source=queueLenASignal;
            record=timeavg,max; interpolationmode=sample-hold);
        @statistic[queueLenB](title="Queue B length"; source=queueLenBSignal;
            record=timeavg,max; interpolationmode=sample-hold);
        @statistic[junctionIdle](title="Junction idle fraction"; source=junctionIdleSignal;
            record=timeavg; interpolationmode=sample-hold);
        @statistic[junctionBusy](title="Junction busy fraction"; source=junctionBusySignal;
            record=timeavg; interpolationmode=sample-hold);
        @statistic[junctionSwitching](title="Junction switching fraction"; source=junctionSwitchingSignal;
            record=timeavg; interpolationmode=sample-hold);
    gates:
        input inA;
        input inB;
        output out;
}
