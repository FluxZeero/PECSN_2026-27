package railway_junction.simulations;

import railway_junction.TrainGenerator;
import railway_junction.RailwayJunction;
import railway_junction.Sink;

network RailwayJunctionNet
{
    parameters:
        @display("bgb=520,260");

    submodules:
        genA: TrainGenerator {	 	// Line A train generator
            lineId = 0;
            @display("p=80,70");
        }
        genB: TrainGenerator {		// Line B train generator
            lineId = 1;
            @display("p=80,190");
        }
        junction: RailwayJunction {	// Shared junction (queues + RTC + server)
            @display("p=260,130");
        }
        sink: Sink {				// System exit (stats collection & message deletion)
            @display("p=440,130");
        }

    connections:
        // Zero-delay links (all delays are modeled inside the junction)
        genA.out --> junction.inA;
        genB.out --> junction.inB;
        junction.out --> sink.in;
}
