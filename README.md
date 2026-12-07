# Project 10 - Railway Junction

Initial OMNeT++ project skeleton for the PECSN 2026/2027 Railway Junction
system.

## Layout

- `src/`: NED/C++ modules and the `TrainMsg` message definition.
- `simulations/`: the network topology and an exploratory `Baseline` config.

The model has two independent train generators, a FIFO queue for each line
inside `RailwayJunction`, a non-preemptive service, a fixed-duration switch,
and a sink that records response times by line.

## First run

Import/configure this directory as an OMNeT++ project in the Windows IDE,
ensure `src/` is included as a source/NED folder, let the IDE generate message
code from `src/TrainMsg.msg`, then build and run the `Baseline` configuration
from `simulations/omnetpp.ini`.

The baseline parameters are only a smoke-test starting point, not calibrated
experimental settings. The model has not yet been built or validated. See the
workspace-level `DEV_LOG.md` for implementation decisions and pending work.