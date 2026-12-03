<h1>README.md</h1>

Everything in this file may be subject to change and I might forget to update it, so details may not be entirely correct

The code in this project has been written by **fishingnet23**, and as such I am the **sole owner** of this repo. 

This project is a calculator that performs **symbolic algebra** and **symbolic calculus** on arbitrary symbolic expressions.

For doccumentation of the key parts of the architecture, see **ARCHITECTURE.md**. 

<h2>Key features (May be subject to change):</h2>

- Expansion and simplification of arbitrarily written combinations of elementary functions over the complex numbers (With some limitations)

- Factorization of arbitrarily written combinations of elementary functions over the complex numbers (With some limitations)

- Symbolic calculus on all the implemented operations (With some limitations)

- LaTex and string serialization of all implementated operations, allowing for entire expressions to be serialized easily for comsumers.

<h2>Key exclusions (May be subject to change):</h2>

- Explicit domain tracking / rigorous domain handling (Though domain isn't entirely ignored)

- Certain domain restrictions on simplifications like instead of sqrt(x^2) -> |x|, sqrt(x^2) -> x

<h2>DISCLAIMER</h2>

While AI has been used to generate test cases for the suite and occasional code maintenance, I assert that the architecture and the overwhelming majority of the implementation is the product of my own research.

However, I won't claim that absolutely every algorithm and every idea is entirely my own invention, since I did write my own implementation / adapted to my architecture certain powerful algorithms like shunting-yard for the parser and Yun's algorithm for factoring out repeated factors in polynomials, among others.

<h2>How  to use</h2>

To try it out, you can build and run the program using CMake in the native preset, then select demo, or you can live host the frontend using the extension to try out the frontend demo.

You will need to install ninja and a c++/c compiler, or use the devcontainer, since those are required to build the project

You're welcome to inspect the src files to your liking, and you can reuse parts of my code as long as you give credit and don't just rip it out one to one.

Thank you for taking the time to inspect my repo !