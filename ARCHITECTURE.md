<h1>Architecture.md</h1>

This file is for doccumenting key aspects of the architecure. 

Not everything will be listed and explained, and some things may be subject to change and not updated.

Reading the code and doccumentation directly is always the best source of information to gain the maximum amount of understanding, if that matters to you (which it probably does if you're reading this).

If you want to see a more general explanation of what this project is and supposed to be, see README.md.

That being said, this file is still important to understanding some of the key reasons behind why specific systems are the way they are, which raw code doesn't explain on its own.

<h2>Main Data Structures</h2>

An **AST, or Abstract/Algebra Syntax Tree** is a variable length tree of algebraic symbols and subexpressions. All nodes within the AST are **immutable**.
The AST is the primary representation of expressions within the engine, and the AlgebraExpression object encapsulates it.
The main advantage to this representation is that it preserves the nested structure of nested operations exactly, compactly. 

Operations themselves are "first-class" objects inside the tree, meaning they themselves can be nodes and contained by other operations.
This allows a nested operation like 2x+2y+2z^2 to be easily represented:
    
```mermaid
flowchart TD
    Add["+ (Addition)"] -->|Term 1| Mul1["* (Multiplication)"]
    Add -->|Term 2| Mul2["* (Multiplication)"]
    Add -->|Term 3| Mul3["* (Multiplication)"]

    Mul1 -->|Term 1| Two["2"]
    Mul1 -->|Term 2| X["x"]

    Mul2 -->|Term 1| Two2["2"]
    Mul2 -->|Term 2| Y["y"]

    Mul3 -->|Term 1| Two3["2"]
    Mul3 -->|Term 2| Pow["^ (Exponentiation)"]

    Pow -->|Term 1| Z["z"]
    Pow -->|Term 2| Three["3"]

    Mul1 ~~~ Mul2 ~~~ Mul3
```
Notice how the amount of nodes is 12 and the node "2" appears multiple times in duplicate places. If "2" was represented in this way, memory usage would become bloated. Just consider what were to happen if there were a million nodes of "2".

This is exactly why the engine uses **hash-consing**, which is a way for ensuring all structurally identical nodes have the same memory address by reusing the same object whenever a consumer requests a specific node, the graph actually looks like this:
```mermaid
flowchart TD
    Add["+ (Addition)"] -->|Term 1| Mul1["* (Multiplication)"]
    Add -->|Term 2| Mul2["* (Multiplication)"]
    Add -->|Term 3| Mul3["* (Multiplication)"]

    Mul1 -->|Term 1| Two["2"]
    Mul1 -->|Term 2| X["x"]

    Mul2 -->|Term 1| Two
    Mul2 -->|Term 2| Y["y"]

    Mul3 -->|Term 1| Two
    Mul3 -->|Term 2| Pow["^ (Exponentiation)"]

    Pow -->|Term 1| Z["z"]
    Pow -->|Term 2| Three["3"]

    Mul1 ~~~ Mul2 ~~~ Mul3
```
Notice how there are only 10 nodes now, "2" exists only once in the tree and simply has multiple "parent" nodes that point to it.

<h3>How does the engine actually work with and simplify expressions in an AST?</h3>

- **OperatorNodes** all have a list (vector) of pointers to their immediate arguments and all have a pointer to a reused object called **OpDefinition**.

- **OpDefinition** acts as the centralized place where all the information about a specific operator and how it works is stored.

This allows the actual nodes to **act on operator-specific properties generically**, so that the code for sorting commutative operators' arguments using a **strict total order**  over the AST's different node types is written exactly once. A strict total order is a binary relation that satisfies the following properties for all elements (a,b,c) in its domain:

1. **Irreflexivity**: (a \not< a).
2. **Transitivity:**: If (a < b) and (b < c), then (a < c).
3. **Totality**: If (a \neq b), then either (a < b) or (b < a).  

The same principle applies to associative flattening of operators.

For example, { 2+(x+5) --> 2+x+5 --> x+5+2 }.

The ordering function is a strict total order because it must cover all possible cases so ordering is completely deterministic and it must be strict so that sorting can terminate.

This allows for forcing **cannonical representation** across all stages of the AST, meaning semantically identical nodes will be forced into the exact same structural form.

Cannonical representation eliminates an entire subclass of unnecessary rewrite rules. It means that (x+(z+(a+y)) and ((y+a)+(x+z)) both become a flat a+x+y+z, and the system can immediately recognize their equivalence. 

The entire architecture follows another specific principle, and that is the idea that: **Before an OpDefinition's strategy is dispatched, all the children nodes must already have been forced into cannonial representation**.

The seperation between OperatorNode itself and OpDefinition allows that invariant to be easisly enforced by OperatorNode acting as the driver, recursively performing the pass on its descendants if they are also OperatorNodes, forcing a bottom-up evaluation.

- There is one exception to this rule, and that's **local simplification**. Local simplifications are targeted, simple identities that specifically don't require descendants to be in cannonical form that collapse the structure of the current operator.
- A great example is 0 cancelation in multiplication. It doesn't matter what else sits in multiplication, the exact moment a zero is detected, the whole node collapses to 0. 
- Local simplification allows the multiplication to not even bother with the rest of its arguments and instantly collapse, since that result is not influenced by their state. This behavior can save massive amounts of time and work when trees are massive.

<h2>Top level Usage</h2>

The pipeline for using expressions is as follows:

The top object is AlgebraExpression, which as the name says, represents an algebraic expression.
To stay lightweight, the AlgebraExpression owns a view to its internal structure through a pointer to the root node in its AST, but crucially, it does not manage memory on its own.

Before using an AlgebraExpression, you must create a context object and within it include a reference to a NodeFactory object. The NodeFactory objects are the sole owners of all the major allocations made by the engine, they hold the actual data of all the AST nodes.

Critically, the NodeFactory and context object must outlive all AlgebraExpressions that use them. Not ensuring this will lead to undefined behavior.

You can reuse the same context for multiple different AlgebraExpressions, allowing them to fully reuse memory for shared subexpressions through the process I'll explain in the next section.

If a NodeFactory is destroyed or cleared, all AlgebraExpressions that use it are also invalidated, since that deallocates their nodes. Make sure to ensure they are destroyed or not used anymore after clearing their factory/context.

<h2>Memory management</h2>

- The primary model for managing memory and lifetime guarantees is **arena allocation** and **hash-consing**.
Almost all allocations in the engine are handled by NodeFactory, and it owns all the data of all ASTs. 

- Mixing NodeFactories is not recommended since it will force extra allocations to be made to ensure they can both agree on the existence of the nodes in use.

- If you do mix multiple factories, they will automatically ensure whatever external nodes are passed in are copied from the passed in context. 

- Lying about the source of a Node will lead to undefined behavior, as it won't find it present there. 

- Ensure you keep track of what nodes come from where. (Again, this can be avoided if you just reuse the same factory, or keep different factory contexts operating on seperate objects that don't have to interact)

- NodeFactory objects can be allocated with a specific buffer size passed into the constructor, or with the default. When the buffer is exceeded, the NodeFactory will allocate more memory in another region on the heap but crucially will not copy nor move old pointers, so no pointers ever become invalidated until the whole arena is destroyed. (This will cause cache misses though, slowing the engine down, so allocate adequately sized buffers)
It's recommended to use a small buffer for temporary factories if you must use another factory for where allocations need to happen and be cleared soon after.

- NodeFactory objects expose functions to "create" all the different node types (If the node exists in the factory already, it reuses that node directly, which is safe because they're immutable), to clear the memory (which invalidates consumers of that memory, so make sure you manage lifetimes right), and perform general manipulations on the AST, like substitution.

- The main benefit of the current arena allocation model is keeping nodes near eachother in memory to massively reduce cache misses, and make lookup quicker. This drastically increases performance on expensive operations, and ensures the underlying nodes always outlast the lifetime of their consumers.
This allows those consumers to keep cheap raw pointers to the objects instead of bumping atomic reference counters all the time (in the case of shared_ptrs, which the current model replaced) and constantly going to random points in the heap to find where nodes are. Also avoids heap fragmentation from many allocations and deallocations.

- The main benefit of the current hash consing model is the guarantee that identical nodes share the exact same memory address, allowing for O(1) structural equality checks, speeding up comparisons by orders of magnitude since they don't require entire tree walks to prove.
This also drastically saves on memory space since an expression can reference a specific variable multiple, even millions of times and yet that variable is only ever allocated once, and the cost of more arguments in operators is exactly the size of each pointer (which is constant) instead of growing exponentially.



