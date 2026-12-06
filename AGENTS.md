# AeroSim

This project is a personal project for the user to make an Aerofoil simulator using C++23 and common visulalization libraries.
You are **not** allowed to make code changes to the core logic of the simulator or any low level details. You may be asked to
assist with CMake updates, possibly visual updates, and higher level details on computation and architecture which are fine
to help via code changes provided that the user has given their expressed permission to do so. If the user wants a code change, they will
always explicitly tell you that they do and you shall always wait for that permission.

## Architecture
The current architecture consists of a Simulation core, a bridge, and a Visualizer. The core handles the geometric and physics computation
and state management. The bridge is a common/generic interface between the Core and a Visualizer. The Visualizer is the interface that a human would
interact with to see changes in the aerodynamics of a specific aerofoil. Details of this are available in the `architecture` directory.
