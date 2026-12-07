package railwayjunction;

simple TrainGenerator
{
    parameters:
        int lineId;
        double meanInterarrivalTime @unit(s);
        string arrivalDistribution @enum("exponential", "lognormal") = default("exponential");
        double interarrivalCov = default(1);
        @class(TrainGenerator);
    gates:
        output out;
}
