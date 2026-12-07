message TrainMsg
{
    int lineId;                 // 0 = Line A, 1 = Line B
    long trainId;               // progressive per-line ID (1, 2, ...) for debugging/traces
    simtime_t arrivalTime;      // simulation time when the train enters the system / queue
    simtime_t commutationTime;  // total time spent waiting while the junction was switching (D)
    simtime_t serviceStartTime; // simulation time when the train begins junction traversal
}
