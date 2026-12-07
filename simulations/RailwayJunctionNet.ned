package railwayjunction.simulations;

import railwayjunction.RailwayJunction;
import railwayjunction.Sink;
import railwayjunction.TrainGenerator;

network RailwayJunctionNet
{
    submodules:
        genA: TrainGenerator;
        genB: TrainGenerator;
        junction: RailwayJunction;
        sink: Sink;
    connections:
        genA.out --> junction.inA;
        genB.out --> junction.inB;
        junction.out --> sink.in;
}
