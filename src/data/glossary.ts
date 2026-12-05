// Glossary entries (SUP-01). Each content batch adds the terms its pages
// define and sets `definedIn` to the page that teaches the term.
// Link to an entry from a page with <GlossaryTerm id="raii">RAII</GlossaryTerm>.

export interface GlossaryEntry {
  /** Anchor on /glossary/, kebab-case. */
  id: string;
  term: string;
  /** Other spellings readers may search for. */
  aliases?: string[];
  definition: string;
  /** Page ID of the page that teaches this term (shown once published). */
  definedIn?: string;
  /** IDs of related glossary entries. */
  related?: string[];
}

export const glossary: GlossaryEntry[] = [
  {
    id: 'abi',
    term: 'ABI (application binary interface)',
    aliases: ['application binary interface', 'binary compatibility'],
    definition:
      'The agreement, below the level of source code, between a compiled program and a library it uses: the sizes and layouts of types, the order of virtual functions, how arguments are passed, and the mangled names of functions. A library change that keeps its ABI lets old programs run with the new library without being rebuilt.',
    definedIn: 'ADV-14',
    related: ['pimpl', 'interface'],
  },
  {
    id: 'abstract-factory-pattern',
    term: 'Abstract Factory pattern',
    aliases: ['abstract factory', 'kit'],
    definition:
      'A design pattern in which a client gets several kinds of related object from one factory object, with one creation function per kind. Each concrete factory creates one family of products, so a client that uses one factory cannot mix families.',
    definedIn: 'PAT-02',
    related: ['design-pattern', 'factory-method-pattern', 'factory-function'],
  },
  {
    id: 'abstraction',
    term: 'Abstraction',
    definition:
      'Describing something by what it does for its users while hiding how it does it. A good abstraction lets callers ignore details that do not affect them.',
    definedIn: 'PRN-01',
    related: ['encapsulation', 'interface'],
  },
  {
    id: 'acceptance-criterion',
    term: 'Acceptance criterion',
    definition:
      'A concrete, checkable condition that must hold for a requirement or use case to count as satisfied. Good criteria can be turned directly into tests.',
    definedIn: 'REQ-06',
    related: ['use-case', 'functional-requirement'],
  },
  {
    id: 'access-control',
    term: 'Access control (public, private, protected)',
    definition:
      'C++ rules that say which code may name a class member. Public members are usable by any code, private members only by the class itself (and its friends), and protected members also by derived classes. Access is checked by the compiler, per class, not per object.',
    definedIn: 'CPP-01',
    related: ['encapsulation', 'invariant'],
  },
  {
    id: 'adapter-pattern',
    term: 'Adapter pattern',
    aliases: ['adapter', 'wrapper'],
    definition:
      "A design pattern in which a small class implements the interface its callers expect and, inside each function, calls an existing class with a different interface, translating arguments and results. Often used at system boundaries to keep a vendor library's terms out of the rest of the program.",
    definedIn: 'PAT-06',
    related: ['design-pattern', 'dependency-inversion'],
  },
  {
    id: 'application-architecture',
    term: 'Application architecture',
    definition:
      'How one application is divided into large parts (layers, modules, components) and the rules about which part may depend on which. It sits between high-level design and low-level design.',
    definedIn: 'ORI-02',
    related: ['high-level-design', 'low-level-design'],
  },
  {
    id: 'artifact',
    term: 'Artifact (design artifact)',
    definition:
      'Something a design step produces that can be written down and checked, such as a list of clarification questions, a requirement, a diagram, or a test.',
    definedIn: 'ORI-03',
  },
  {
    id: 'assumption',
    term: 'Assumption',
    definition:
      'An answer that a design is working with but that nobody with the authority to decide has confirmed. Assumptions are labelled so they can be checked before they shape too much of the design.',
    definedIn: 'REQ-05',
    related: ['clarification-question'],
  },
  {
    id: 'backpressure',
    term: 'Backpressure',
    aliases: ['bounded queue'],
    definition:
      'Making the fact that a consumer has fallen behind reach the producers, so that they wait, are refused, or lose items on purpose instead of filling memory. A bounded queue gives backpressure by saying what push does when the queue is full.',
    definedIn: 'ADV-08',
    related: ['cooperative-cancellation', 'data-race'],
  },
  {
    id: 'bridge-pattern',
    term: 'Bridge pattern',
    aliases: ['bridge'],
    definition:
      'A design pattern for a design that varies in two independent ways: it splits the classes into two hierarchies, an abstraction and an implementation, and the abstraction uses the implementation only through one interface of low-level operations. Either side can then grow without one class per combination.',
    definedIn: 'PAT-07',
    related: ['design-pattern', 'abstraction', 'composition'],
  },
  {
    id: 'builder-pattern',
    term: 'Builder pattern',
    aliases: ['builder', 'fluent builder'],
    definition:
      'A design pattern in which a separate builder object collects the parts of a complex object through named steps, in any order, and a final build() checks them together and creates the finished object, so the object is valid from the moment it exists.',
    definedIn: 'PAT-03',
    related: ['design-pattern', 'factory-method-pattern', 'invariant'],
  },
  {
    id: 'cache-invalidation',
    term: 'Cache invalidation',
    aliases: ['invalidation', 'stale data'],
    definition:
      'Whatever makes a cache stop serving a copy that no longer matches the source: a time to live, removing the copy when the data is written, a change notification, or a key that includes a version. A copy served after the source changed is stale data.',
    definedIn: 'ADV-10',
    related: ['time-to-live', 'proxy-pattern'],
  },
  {
    id: 'cache-locality',
    term: 'Cache locality',
    aliases: ['locality', 'memory locality'],
    definition:
      'How well a program uses the processor caches: whether it uses most of each cache line it fetches from memory, and reads memory in an order the processor can predict. A vector walked from front to back has good locality; objects reached through a pointer each have poor locality.',
    definedIn: 'ADV-11',
    related: ['struct-of-arrays'],
  },
  {
    id: 'clarification-question',
    term: 'Clarification question',
    definition:
      'A question asked about a gap or ambiguity in a request before designing, so that the gap becomes a confirmed decision rather than an accident in the code. The most important ones are those whose different answers lead to different designs.',
    definedIn: 'REQ-02',
    related: ['assumption', 'stakeholder'],
  },
  {
    id: 'cohesion',
    term: 'Cohesion',
    definition:
      'How closely the responsibilities inside one class or module belong together. High cohesion means a unit has one clear purpose and changes for one kind of reason.',
    definedIn: 'PRN-02',
    related: ['coupling', 'responsibility'],
  },
  {
    id: 'command-query-separation',
    term: 'Command-query separation',
    aliases: ['CQS', 'commands and queries'],
    definition:
      'Keeping functions that change an object (commands) apart from functions that only report on it (queries), so that asking a question never changes the answer. In C++, queries are usually const member functions.',
    definedIn: 'MOD-12',
    related: ['const-correctness'],
  },
  {
    id: 'const-correctness',
    term: 'Const correctness',
    aliases: ['const'],
    definition:
      'Using const consistently so that the compiler enforces which functions and references may modify an object. A const member function promises not to change the observable state of the object.',
    definedIn: 'CPP-04',
  },
  {
    id: 'constraint',
    term: 'Constraint',
    definition:
      'A limit on the solution that is fixed from outside the design, such as a required platform, an existing system that must be used, or a law. Unlike a requirement, it does not describe behaviour; it narrows the choices for building it.',
    definedIn: 'REQ-04',
    related: ['functional-requirement', 'non-functional-requirement'],
  },
  {
    id: 'context-diagram',
    term: 'Context diagram',
    definition:
      "A diagram that shows a system as one box, with the people and outside systems it exchanges information with around it. It shows where the system's boundary is.",
    definedIn: 'REQ-03',
    related: ['scope', 'stakeholder'],
  },
  {
    id: 'cooperative-cancellation',
    term: 'Cooperative cancellation',
    aliases: ['stop token'],
    definition:
      'Stopping work by asking it to stop and letting the running code check the request at points where stopping is safe. C++ offers no safe way to kill a thread, so std::stop_source requests a stop and the code holding a std::stop_token checks it.',
    definedIn: 'ADV-07',
    related: ['data-race', 'raii'],
  },
  {
    id: 'coupling',
    term: 'Coupling',
    definition:
      'How much one part of a program depends on the details of another. Loose coupling means a change in one unit rarely forces changes in others.',
    definedIn: 'PRN-02',
    related: ['cohesion', 'dependency-injection'],
  },
  {
    id: 'dangling-reference',
    term: 'Dangling reference or pointer',
    aliases: ['dangling pointer', 'use after free'],
    definition:
      'A reference or pointer that still refers to an object whose lifetime has ended. Using it is undefined behaviour.',
    definedIn: 'CPP-05',
    related: ['lifetime', 'undefined-behaviour'],
  },
  {
    id: 'data-race',
    term: 'Data race',
    definition:
      'Two threads access the same memory location without synchronization, and at least one access is a write. In C++ a data race is undefined behaviour.',
    definedIn: 'ADV-05',
    related: ['undefined-behaviour', 'race-condition'],
  },
  {
    id: 'deadlock',
    term: 'Deadlock',
    aliases: ['lock-order inversion'],
    definition:
      'Two or more threads each wait for a lock that another of them holds, so none can ever continue. It needs mutual exclusion, hold and wait, no preemption, and circular wait all at once; taking locks together or in one fixed order prevents it.',
    definedIn: 'ADV-06',
    related: ['data-race'],
  },
  {
    id: 'deep-copy',
    term: 'Deep copy',
    aliases: ['shallow copy'],
    definition:
      'A copy that also copies every object the original owns, all the way down, so the copy and the original share nothing. A shallow copy copies only the pointers, so both end up pointing at the same parts.',
    definedIn: 'PAT-04',
    related: ['prototype-pattern', 'ownership'],
  },
  {
    id: 'delivery-framework',
    term: 'Delivery framework',
    definition:
      'A fixed order of five steps for presenting a design: requirements, entities and relationships, class design, implementation, and extensibility. Each step produces a short written output.',
    definedIn: 'ORI-03',
    related: ['artifact'],
  },
  {
    id: 'dependency-injection',
    term: 'Dependency injection',
    definition:
      'Giving an object the collaborators it needs (usually through its constructor) instead of letting it create or look them up itself. It makes dependencies visible and replaceable in tests.',
    definedIn: 'PRN-07',
    related: ['dependency-inversion', 'coupling'],
  },
  {
    id: 'dependency-inversion',
    term: 'Dependency inversion principle',
    aliases: ['DIP'],
    definition:
      'High-level policy should not depend on low-level details; both should depend on abstractions that the high-level side owns. The D in SOLID.',
    definedIn: 'PRN-12',
    related: ['solid', 'interface', 'dependency-injection'],
  },
  {
    id: 'decorator-pattern',
    term: 'Decorator pattern',
    aliases: ['decorator'],
    definition:
      'A design pattern that adds behaviour to an object by wrapping it in another object with the same interface. The wrapper does its own step and passes each call on to the object it wraps, so wrappers can be stacked in any number and order without changing the wrapped class.',
    definedIn: 'PAT-09',
    related: ['design-pattern', 'composition', 'adapter-pattern'],
  },
  {
    id: 'design-pattern',
    term: 'Design pattern',
    definition:
      'A named, reusable solution shape for a recurring design problem, together with its trade-offs. A pattern is applied when the problem is present, not added for its own sake.',
    definedIn: 'PAT-00',
  },
  {
    id: 'design-debt',
    term: 'Design debt',
    aliases: ['technical debt'],
    definition:
      'A design shortcut, or a design that no longer fits, that makes later changes cost more. Like a loan, it can be taken on deliberately; fixing it costs the principal, and each change made in the meantime pays interest.',
    definedIn: 'TST-07',
    related: ['design-smell', 'refactoring'],
  },
  {
    id: 'design-smell',
    term: 'Design smell',
    aliases: ['code smell'],
    definition:
      'A visible feature of code that often goes with a design problem, such as one change needing edits in many files. A smell is a reason to look closer, not proof that something is wrong.',
    definedIn: 'TST-07',
    related: ['design-debt', 'refactoring', 'god-class'],
  },
  {
    id: 'domain-model',
    term: 'Domain model',
    definition:
      'The set of concepts, rules, and relationships of the problem area, expressed as types and functions in code.',
    definedIn: 'MOD-07',
    related: ['entity', 'value-object'],
  },
  {
    id: 'encapsulation',
    term: 'Encapsulation',
    definition:
      'Keeping data and the rules that protect it together, and allowing changes only through operations that keep the object valid.',
    definedIn: 'PRN-01',
    related: ['abstraction', 'invariant'],
  },
  {
    id: 'entity',
    term: 'Entity',
    definition:
      'A domain object with an identity that stays the same while its attributes change, such as an order with an order number.',
    definedIn: 'MOD-02',
    related: ['value-object', 'domain-model'],
  },
  {
    id: 'equality-operator',
    term: 'Equality operator (operator==)',
    aliases: ['operator=='],
    definition:
      'The function that defines when two objects are equal. In C++20, operator== can be defaulted, and a != b is rewritten in terms of ==. For entities, equality usually means "same identity"; for value objects, "same values".',
    definedIn: 'MOD-03',
    related: ['entity', 'value-object'],
  },
  {
    id: 'facade-pattern',
    term: 'Facade pattern',
    aliases: ['facade'],
    definition:
      'A design pattern in which one class gives a group of classes that must be used together a small interface for the jobs most callers need, and knows which of them to call in which order. The classes behind it stay usable directly, for callers that need finer control.',
    definedIn: 'PAT-10',
    related: ['design-pattern', 'god-class', 'mediator-pattern'],
  },
  {
    id: 'exponential-backoff',
    term: 'Exponential backoff',
    aliases: ['backoff', 'jitter'],
    definition:
      'Waiting longer before each retry, typically doubling the wait each time up to a cap, so that a failing service is not hit again at once. Jitter makes each wait random, between zero and the limit, so that clients that failed together do not all retry at the same moment.',
    definedIn: 'ADV-09',
    related: ['idempotency', 'backpressure'],
  },
  {
    id: 'failure-scenario',
    term: 'Failure scenario',
    definition:
      'One specific way part of a system or an outside system can go wrong, such as a printer jamming part-way through a job, together with how it is detected, how it is handled, and what the user sees.',
    definedIn: 'REQ-08',
    related: ['invariant', 'use-case'],
  },
  {
    id: 'flaky-test',
    term: 'Flaky test',
    aliases: ['flaky', 'intermittent test failure'],
    definition:
      'A test that sometimes passes and sometimes fails on the same code, usually because it depends on timing, the order threads run in, or other state it does not control. Rerunning it until it passes hides real bugs that fail the same way.',
    definedIn: 'TST-04',
    related: ['stress-test', 'race-condition'],
  },
  {
    id: 'fragile-base-class',
    term: 'Fragile base class',
    definition:
      'The problem that a change inside a base class, even one that keeps its declarations the same, can break derived classes, because they depend on how and when the base calls their overrides.',
    definedIn: 'PAT-22',
    related: ['template-method-pattern'],
  },
  {
    id: 'functional-requirement',
    term: 'Functional requirement',
    definition:
      'A statement of what the system must do, such as "a member can reserve an available book".',
    definedIn: 'REQ-04',
    related: ['non-functional-requirement', 'acceptance-criterion'],
  },
  {
    id: 'factory-function',
    term: 'Factory function',
    aliases: ['simple factory', 'creation function'],
    definition:
      'A function that creates an object whose concrete type it chooses, usually from a name or a setting, and returns it through a pointer to a base class, in modern C++ a std::unique_ptr. It puts the choice of class in one place; it is not itself one of the classic design patterns.',
    definedIn: 'PAT-01',
    related: ['factory-method-pattern', 'unique-ptr'],
  },
  {
    id: 'factory-method-pattern',
    term: 'Factory Method pattern',
    aliases: ['factory method'],
    definition:
      'A design pattern in which a base class does its work with an object it does not create itself: it calls a virtual function, the factory method, that each derived class overrides to create the right concrete type.',
    definedIn: 'PAT-01',
    related: ['design-pattern', 'factory-function', 'template-method-pattern'],
  },
  {
    id: 'god-class',
    term: 'God class',
    aliases: ['god object'],
    definition:
      "A class that holds most of a program's data and applies most of its rules, while the other classes are only bags of fields. Every new requirement changes it.",
    definedIn: 'MOD-11',
    related: ['cohesion', 'responsibility'],
  },
  {
    id: 'high-level-design',
    term: 'High-level design',
    aliases: ['system design'],
    definition:
      'Design of a whole system across processes and machines: services, data stores, networking, scaling, and deployment. Low-level design works inside one of those parts.',
    definedIn: 'ORI-02',
    related: ['application-architecture', 'low-level-design'],
  },
  {
    id: 'idempotency',
    term: 'Idempotency',
    aliases: ['idempotent'],
    definition:
      'The property of an operation that has the same effect whether it is applied once or several times. It matters wherever a message or request can arrive twice, for example after a network retry.',
    definedIn: 'ADV-09',
    related: ['failure-scenario'],
  },
  {
    id: 'information-hiding',
    term: 'Information hiding',
    definition:
      'Putting each design decision that is likely to change inside one module or class, so that changing the decision changes only that place. Encapsulation enforces it; abstraction is what other code sees instead.',
    definedIn: 'PRN-01',
    related: ['encapsulation', 'abstraction'],
  },
  {
    id: 'interface-segregation',
    term: 'Interface segregation principle',
    aliases: ['ISP', 'role interface', 'fat interface'],
    definition:
      'No client should be forced to depend on functions it does not use. Instead of one wide interface, give each kind of client a small role interface with what it needs; one class may implement several roles.',
    definedIn: 'PRN-11',
    related: ['solid', 'interface', 'liskov-substitution', 'cohesion'],
  },
  {
    id: 'interface',
    term: 'Interface (abstract class)',
    definition:
      'In C++, usually a class with only pure virtual functions and a virtual destructor. Callers depend on the interface; concrete classes implement it.',
    definedIn: 'CPP-10',
    related: ['polymorphism', 'virtual-destructor'],
  },
  {
    id: 'invariant',
    term: 'Invariant',
    definition:
      'A condition that must be true for an object (or system) whenever it is observed from outside, for example "the balance is never negative". Constructors establish invariants and member functions preserve them.',
    definedIn: 'MOD-06',
    related: ['encapsulation'],
  },
  {
    id: 'leaky-abstraction',
    term: 'Leaky abstraction',
    definition:
      'An abstraction whose callers must know something it was meant to hide, such as how data is stored, which hardware is used, or how slow a call is, in order to use it correctly.',
    definedIn: 'PRN-01',
    related: ['abstraction', 'encapsulation'],
  },
  {
    id: 'separation-of-concerns',
    term: 'Separation of concerns',
    definition:
      'Giving each concern (one kind of question the code answers, such as reading input, applying a business rule, formatting output, or ordering the steps) its own function, file, or class, so that a change to one concern touches only that place.',
    definedIn: 'PRN-03',
    related: ['cohesion', 'coupling'],
  },
  {
    id: 'composition',
    term: 'Composition',
    definition:
      "Building an object's behaviour from other objects it holds or is given, which can be swapped or combined, instead of from a base class it inherits implementation from.",
    definedIn: 'PRN-04',
    related: ['interface', 'polymorphism', 'variation-point'],
  },
  {
    id: 'composite-pattern',
    term: 'Composite pattern',
    aliases: ['composite'],
    definition:
      'A design pattern that arranges objects in a tree of parts and wholes and gives single objects (leaves) and groups of objects (composites) the same interface, so that code can use a part or a whole the same way. A composite answers an operation by applying it to each of its children.',
    definedIn: 'PAT-08',
    related: ['design-pattern', 'composition', 'ownership'],
  },
  {
    id: 'composition-root',
    term: 'Composition root',
    definition:
      'The one place in a program (often main) that creates the real objects and connects them, so that every other class only receives the collaborators it needs.',
    definedIn: 'PRN-07',
    related: ['dependency-injection'],
  },
  {
    id: 'variation-point',
    term: 'Variation point',
    definition:
      'A place in a design where several behaviours must be supported and can change independently of the code that uses them, such as carriers that each price shipping differently. A difference in data alone is not a variation point.',
    definedIn: 'PRN-04',
    related: ['interface', 'composition'],
  },
  {
    id: 'dry',
    term: "DRY (Don't Repeat Yourself)",
    definition:
      'The rule that each piece of knowledge in a program (a business rule, a format, a constant) should have one home, so that a change to it is made in one place. It is about duplicated knowledge, not about similar-looking code.',
    definedIn: 'PRN-05',
    related: ['wrong-abstraction', 'yagni', 'kiss'],
  },
  {
    id: 'wrong-abstraction',
    term: 'Wrong abstraction',
    definition:
      'Shared code created by merging things that only looked alike, so that it couples rules with different owners and reasons to change. It usually grows flags or parameters for each caller, and is fixed by splitting it again.',
    definedIn: 'PRN-05',
    related: ['dry'],
  },
  {
    id: 'kiss',
    term: 'KISS (Keep It Simple)',
    definition:
      'The rule to choose the design with the fewest moving parts and concepts that still meets the real requirements. It does not mean the fewest lines, or skipping tests and error handling.',
    definedIn: 'PRN-05',
    related: ['yagni', 'dry'],
  },
  {
    id: 'refactoring',
    term: 'Refactoring',
    definition:
      'Changing the structure of code without changing what it does, in small steps that are each checked by tests. Adding a feature is a separate step that comes before or after, not during.',
    definedIn: 'PRN-14',
    related: ['characterization-test', 'single-responsibility', 'separation-of-concerns'],
  },
  {
    id: 'cardinality',
    term: 'Cardinality (of a metric)',
    aliases: ['label cardinality', 'high cardinality'],
    definition:
      'The number of different series a metric has: one for each combination of its label values. A label with a closed set of values, such as an outcome, keeps it small; a label taken from input, such as a request ID or a user-supplied name, can create series without limit and exhaust memory.',
    definedIn: 'ADV-15',
    related: ['observability'],
  },
  {
    id: 'characterization-test',
    term: 'Characterization test',
    aliases: ['golden test', 'pinning test'],
    definition:
      'A test that records what existing code does today, right or wrong, so that a refactoring can prove it changed nothing. It describes current behaviour rather than a requirement.',
    definedIn: 'PRN-14',
    related: ['refactoring', 'test-double', 'golden-master'],
  },
  {
    id: 'golden-master',
    term: 'Golden master',
    aliases: ['golden-master test', 'approval test', 'snapshot test'],
    definition:
      'A characterization test that runs code over many inputs, writes each result as a line of text, and compares the lines with a file recorded before a change. A difference names the inputs whose results changed. The recording is checked by reading it, and recorded again only for a deliberate change of behaviour, whose diff is reviewed.',
    definedIn: 'TST-05',
    related: ['characterization-test', 'refactoring'],
  },
  {
    id: 'speculative-generality',
    term: 'Speculative generality',
    definition:
      'Abstraction added for variation that does not exist yet: an interface with one implementation and no test double, a factory with one product, options nobody sets. It costs reading and change effort now for a future that may never come.',
    definedIn: 'PRN-13',
    related: ['yagni', 'kiss', 'abstraction', 'wrong-abstraction'],
  },
  {
    id: 'yagni',
    term: "YAGNI (You Aren't Gonna Need It)",
    definition:
      'The rule not to build features or extension points that no current requirement asks for. It does not excuse code that is hard to change; good structure is what keeps later features cheap.',
    definedIn: 'PRN-05',
    related: ['kiss', 'dry'],
  },
  {
    id: 'lifetime',
    term: 'Lifetime',
    definition:
      'The period during which an object exists and may be used: from the end of its construction to the start of its destruction.',
    definedIn: 'CPP-02',
    related: ['ownership', 'raii', 'dangling-reference'],
  },
  {
    id: 'liskov-substitution',
    term: 'Liskov substitution principle',
    aliases: ['LSP', 'substitutability'],
    definition:
      "Code that works with a base type must keep working, unchanged, when given any derived type. A derived class may not demand more of its callers (stronger preconditions), promise less (weaker postconditions), or break the base class's invariants.",
    definedIn: 'PRN-10',
    related: ['solid', 'contract', 'invariant', 'polymorphism'],
  },
  {
    id: 'contract',
    term: 'Contract',
    aliases: ['precondition', 'postcondition', 'design by contract'],
    definition:
      'What a function or class promises and what it requires: preconditions (what must be true before a call), postconditions (what is true after it, including which errors it may report), and invariants (what is always true of an object between calls).',
    definedIn: 'PRN-10',
    related: ['invariant', 'liskov-substitution', 'interface'],
  },
  {
    id: 'contract-test',
    term: 'Contract test',
    aliases: ['interface test'],
    definition:
      'A set of checks written once for an interface and run against every implementation of it, so that each implementation is shown to keep the same promises. It finds the implementation that behaves differently, which tests that use only one implementation, or a test double, cannot.',
    definedIn: 'TST-01',
    related: ['contract', 'liskov-substitution', 'test-double'],
  },
  {
    id: 'low-level-design',
    term: 'Low-level design',
    aliases: ['LLD', 'object-oriented design'],
    definition:
      'Design inside one program or component: the classes, interfaces, responsibilities, data structures, and interactions that implement the requirements, and the reasons for choosing them.',
    definedIn: 'ORI-02',
    related: ['high-level-design', 'application-architecture'],
  },
  {
    id: 'move-semantics',
    term: 'Move semantics',
    definition:
      'Transferring the resources of an object that is no longer needed into another object instead of copying them. The moved-from object stays valid but its value is unspecified unless the type documents it.',
    definedIn: 'CPP-08',
    related: ['rule-of-five', 'unique-ptr'],
  },
  {
    id: 'non-functional-requirement',
    term: 'Non-functional requirement',
    aliases: ['quality attribute', 'NFR'],
    definition:
      'A requirement about how well the system must work rather than what it does: for example latency, reliability, security, or maintainability.',
    definedIn: 'REQ-04',
    related: ['functional-requirement'],
  },
  {
    id: 'non-virtual-interface',
    term: 'Non-virtual interface (NVI)',
    aliases: ['NVI', 'non-virtual interface idiom'],
    definition:
      'A C++ idiom: a class exposes public non-virtual functions that call private (or protected) virtual ones, so the base class controls what happens around every customisable step and callers cannot bypass it.',
    definedIn: 'PAT-22',
    related: ['template-method-pattern'],
  },
  {
    id: 'open-closed',
    term: 'Open/closed principle',
    aliases: ['OCP', 'open for extension, closed for modification'],
    definition:
      'A module should be open for extension and closed for modification: a likely kind of change can be made by adding new code or data, without editing code that already works. It applies to the kinds of change you expect, not to every change.',
    definedIn: 'PRN-09',
    related: ['solid', 'variation-point', 'interface', 'yagni'],
  },
  {
    id: 'object-slicing',
    term: 'Object slicing',
    aliases: ['slicing'],
    definition:
      'Copying a derived-class object into a base-class object by value, which keeps only the base part. The derived data and overridden behaviour are lost.',
    definedIn: 'CPP-10',
    related: ['polymorphism'],
  },
  {
    id: 'observability',
    term: 'Observability',
    aliases: ['telemetry', 'logs, metrics, and traces'],
    definition:
      'How well a running program can be understood from the outside, from what it records: structured log lines about individual events, metrics that count and time things cheaply, and traces that follow one request through its steps. In a design, it is best reached through a port the core calls with events in its own words, so that the record format is an adapter decision.',
    definedIn: 'ADV-15',
    related: ['cardinality', 'dependency-injection', 'composition-root', 'test-double'],
  },
  {
    id: 'order-of-magnitude-estimate',
    term: 'Order-of-magnitude estimate',
    aliases: ['back-of-the-envelope estimate'],
    definition:
      'A rough calculation, from a few stated numbers and assumptions, of whether a quantity such as load, memory, or storage is closer to tens, thousands, or millions. It is usually enough to choose a design and to rule out designs the numbers do not need.',
    definedIn: 'REQ-07',
    related: ['non-functional-requirement', 'assumption'],
  },
  {
    id: 'ownership',
    term: 'Ownership',
    definition:
      'Responsibility for ending an object’s lifetime and releasing its resources. Every resource should have a clear owner; other code only observes it.',
    definedIn: 'CPP-05',
    related: ['lifetime', 'raii', 'unique-ptr', 'shared-ptr'],
  },
  {
    id: 'pimpl',
    term: 'PImpl (pointer to implementation)',
    aliases: ['pointer to implementation', 'compilation firewall'],
    definition:
      'A C++ idiom in which a class holds only a pointer to a private implementation struct that its header declares but does not define. Users cannot see or depend on the hidden fields, so they can change without recompiling users or, in a shared library, without breaking its ABI.',
    definedIn: 'ADV-14',
    related: ['abi', 'encapsulation', 'bridge-pattern', 'unique-ptr'],
  },
  {
    id: 'polymorphism',
    term: 'Polymorphism',
    definition:
      'Using one interface for different types. Dynamic polymorphism chooses the implementation at run time through virtual functions; static polymorphism chooses it at compile time through templates.',
    definedIn: 'CPP-13',
    related: ['interface', 'object-slicing'],
  },
  {
    id: 'policy-based-design',
    term: 'Policy-based design',
    aliases: ['policy', 'policy class'],
    definition:
      'Building a class template from several independent choices, each supplied as a template argument called a policy, such as how a logger formats a line and where it writes it. The choices are fixed when the program is compiled, so there are no virtual calls, but each combination is a separate type.',
    definedIn: 'ADV-12',
    related: ['strategy-pattern', 'polymorphism', 'variation-point'],
  },
  {
    id: 'property-based-test',
    term: 'Property-based test',
    aliases: ['property test', 'property-based testing', 'shrinking'],
    definition:
      'A test that states something that must be true for every valid input, such as "the parts add up to the total", and checks it on many generated inputs instead of a few hand-picked ones. The inputs usually come from a fixed seed so a failure can be repeated, and a failing input is shrunk to a simpler one that still fails.',
    definedIn: 'TST-03',
    related: ['invariant', 'contract-test'],
  },

  {
    id: 'prototype-pattern',
    term: 'Prototype pattern',
    aliases: ['Prototype', 'virtual clone'],
    definition:
      'A creational design pattern that makes new objects by copying a configured object, through a virtual clone() member function, so code that knows the object only through a base class can still make an exact, independent copy.',
    definedIn: 'PAT-04',
    related: ['deep-copy', 'object-slicing', 'design-pattern'],
  },
  {
    id: 'proxy-pattern',
    term: 'Proxy pattern',
    aliases: ['proxy', 'virtual proxy', 'protection proxy'],
    definition:
      'A design pattern in which a stand-in object with the same interface as a real object controls access to it: for example by creating it only when it is first needed, checking whether the caller may use it, keeping results, or reaching it in another process. Clients cannot tell the proxy from the real object.',
    definedIn: 'PAT-12',
    related: ['design-pattern', 'decorator-pattern', 'interface'],
  },
  {
    id: 'flyweight-pattern',
    term: 'Flyweight pattern',
    aliases: ['flyweight', 'intrinsic state', 'extrinsic state'],
    definition:
      'A design pattern that saves memory when very many objects repeat part of their state: the repeated part (intrinsic state) is held once in an immutable shared object, made by a factory, and the part that differs per use (extrinsic state) is kept by each user or passed in.',
    definedIn: 'PAT-11',
    related: ['design-pattern', 'proxy-pattern'],
  },
  {
    id: 'chain-of-responsibility-pattern',
    term: 'Chain of Responsibility pattern',
    aliases: ['chain of responsibility', 'handler chain', 'successor'],
    definition:
      'A design pattern in which a request is passed along a sequence of handlers until one of them deals with it. Each handler decides on its own whether to take the request or pass it to the next; the sender sees only the start of the chain and does not know which handler will answer.',
    definedIn: 'PAT-13',
    related: ['design-pattern', 'decorator-pattern'],
  },
  {
    id: 'iterator-pattern',
    term: 'Iterator pattern',
    aliases: ['iterator', 'iterator invalidation', 'iterator category'],
    definition:
      'A design pattern in which a small object, the iterator, holds a position in a collection and knows how to read the element there and move to the next, so code can walk the collection without seeing how it is stored. In C++ the pattern is a set of conventions (begin, end, *, ++, ==) that the standard library, range-for, and algorithms rely on.',
    definedIn: 'PAT-16',
    related: ['design-pattern', 'composite-pattern'],
  },
  {
    id: 'memento-pattern',
    term: 'Memento pattern',
    aliases: ['memento', 'snapshot', 'originator', 'caretaker'],
    definition:
      'A design pattern in which an object (the originator) saves its own state as an opaque value (the memento), which other code (the caretaker) keeps and later hands back so the object can restore that state. Only the originator can read what a memento contains, so saving and restoring do not expose its internals.',
    definedIn: 'PAT-18',
    related: ['design-pattern', 'command-pattern', 'encapsulation'],
  },
  {
    id: 'interpreter-pattern',
    term: 'Interpreter pattern',
    aliases: ['interpreter', 'abstract syntax tree', 'grammar', 'recursive descent'],
    definition:
      'A design pattern in which each rule of a small language is a class, so a sentence in the language becomes a tree of objects (an abstract syntax tree) that is evaluated by asking its root, which asks its children. Building the tree, for example by parsing text, is a separate step.',
    definedIn: 'PAT-15',
    related: ['design-pattern', 'composite-pattern'],
  },
  {
    id: 'visitor-pattern',
    term: 'Visitor pattern',
    aliases: ['visitor', 'accept', 'visit'],
    definition:
      "A design pattern that puts each operation on a stable set of classes into a class of its own, the visitor, with one visit function per class. Each element has an accept function that calls the visitor's function for its own type. New operations need no change to the elements; a new kind of element changes every visitor, and the compiler finds each one.",
    definedIn: 'PAT-23',
    related: ['design-pattern', 'composite-pattern', 'double-dispatch'],
  },
  {
    id: 'double-dispatch',
    term: 'double dispatch',
    aliases: [],
    definition:
      "Choosing which code to run from the dynamic types of two objects rather than one. C++ virtual calls choose by one type only, so the Visitor pattern makes two calls: a virtual accept on the element, which then calls a virtual visit on the visitor with the element's exact type.",
    definedIn: 'PAT-23',
    related: ['visitor-pattern'],
  },
  {
    id: 'raii',
    term: 'RAII',
    aliases: ['resource acquisition is initialization'],
    definition:
      'Resource Acquisition Is Initialization: an object acquires a resource in its constructor and releases it in its destructor, so the resource is released on every path out of the scope, including exceptions.',
    definedIn: 'CPP-06',
    related: ['ownership', 'lifetime'],
  },
  {
    id: 'race-condition',
    term: 'Race condition',
    aliases: ['check then act'],
    definition:
      'A result that depends on how threads happen to interleave, such as a reader seeing two values at different moments, or a check whose answer is out of date by the time the action runs. It can happen even when every single access is safe, so it is not the same as a data race.',
    definedIn: 'ADV-05',
    related: ['data-race', 'invariant'],
  },
  {
    id: 'responsibility',
    term: 'Responsibility',
    definition:
      'Something a class knows or does on behalf of the rest of the program. Assigning responsibilities well is the core of object-oriented design.',
    definedIn: 'MOD-01',
    related: ['cohesion'],
  },
  {
    id: 'rule-of-five',
    term: 'Rule of five',
    definition:
      'If a class needs a user-defined destructor, copy constructor, copy assignment, move constructor, or move assignment, it usually needs to define or delete all five.',
    definedIn: 'CPP-09',
    related: ['rule-of-zero', 'move-semantics'],
  },
  {
    id: 'rule-of-zero',
    term: 'Rule of zero',
    definition:
      'Prefer classes that need none of the five special member functions, because their members (such as std::vector or std::unique_ptr) already manage resources correctly.',
    definedIn: 'CPP-09',
    related: ['rule-of-five', 'raii'],
  },
  {
    id: 'scope',
    term: 'Scope',
    definition:
      'What a system does and, just as important, what it deliberately does not do. A scope statement lists what is in and an explicit set of exclusions, each with a reason.',
    definedIn: 'REQ-03',
    related: ['scope-creep', 'context-diagram'],
  },
  {
    id: 'scope-creep',
    term: 'Scope creep',
    definition:
      "The gradual growth of a system's scope through small additions that nobody decided as a whole, often adding features that serve none of the system's goals.",
    definedIn: 'REQ-03',
    related: ['scope'],
  },
  {
    id: 'seam',
    term: 'Seam',
    aliases: ['link seam', 'interface seam', 'template seam'],
    definition:
      'A place where the behaviour of code can be changed without editing that code, so a test can put a double there. In C++ the common seams are an interface (a virtual function), a template or function parameter, and the link step (choosing which definition of a function is linked in).',
    definedIn: 'TST-02',
    related: ['test-double', 'dependency-injection'],
  },
  {
    id: 'shared-mutable-state',
    term: 'Shared mutable state',
    aliases: ['global mutable state'],
    definition:
      'Data that several parts of a program can both reach and change, such as a global, a singleton, or an object held through several non-const shared pointers. Results then depend on what other code did to it, tests affect each other, and threads need locks to use it safely.',
    definedIn: 'PAT-34',
    related: ['singleton-pattern', 'shared-ptr'],
  },
  {
    id: 'shared-ptr',
    term: 'std::shared_ptr',
    aliases: ['shared_ptr', 'shared pointer'],
    definition:
      'A smart pointer for shared ownership: the object is destroyed when the last shared_ptr to it is destroyed or reset. Use it only when ownership is genuinely shared.',
    definedIn: 'CPP-07',
    related: ['unique-ptr', 'weak-ptr', 'ownership'],
  },
  {
    id: 'single-responsibility',
    term: 'Single responsibility principle',
    aliases: ['SRP', 'reason to change', 'actor'],
    definition:
      "A class or module should have one reason to change, where a reason to change is an actor: a person or group who can ask for changes. Shared facts may serve many actors; each actor's rules belong in their own place.",
    definedIn: 'PRN-08',
    related: ['solid', 'cohesion', 'separation-of-concerns'],
  },
  {
    id: 'singleton-pattern',
    term: 'Singleton pattern',
    aliases: ['Singleton', 'Meyers singleton'],
    definition:
      'A creational design pattern that allows a class only one object and gives the whole program one global way to reach it. In C++ it is usually written with a function-local static. It hides dependencies and shares state between tests, so passing the object in is usually better.',
    definedIn: 'PAT-05',
    related: ['composition-root', 'dependency-injection', 'design-pattern'],
  },
  {
    id: 'solid',
    term: 'SOLID',
    definition:
      'Five design principles: single responsibility, open/closed, Liskov substitution, interface segregation, and dependency inversion. They are guidelines with costs, not laws.',
    definedIn: 'PRN-08',
    related: ['dependency-inversion'],
  },
  {
    id: 'stakeholder',
    term: 'Stakeholder',
    definition:
      'Anyone who uses a system, runs it, pays for it, is affected by it, or can decide something about it. Users are only one kind of stakeholder.',
    definedIn: 'REQ-03',
    related: ['scope', 'clarification-question'],
  },
  {
    id: 'law-of-demeter',
    term: 'Law of Demeter',
    aliases: ['principle of least knowledge', 'train wreck'],
    definition:
      "A guideline about coupling: a function should call only itself, its parameters, objects it creates, and its own data members, not objects that those returned. Chains through plain values, fluent builders, and range pipelines are not a problem; reaching through an object to change another object's state is.",
    definedIn: 'PRN-06',
    related: ['tell-dont-ask', 'coupling', 'encapsulation'],
  },
  {
    id: 'state-pattern',
    term: 'State pattern',
    definition:
      'A design pattern in which an object delegates each event to an object (or value) representing its current stage in a lifecycle; each stage holds its own data and rules and decides which stage comes next.',
    definedIn: 'PAT-20',
    related: ['design-pattern', 'strategy-pattern'],
  },
  {
    id: 'command-pattern',
    term: 'Command pattern',
    aliases: ['command'],
    definition:
      'A design pattern that turns each request into an object holding what it needs to run and, when needed, to be reversed, so the code that runs requests can keep, list, group, queue, or undo them without knowing what they do.',
    definedIn: 'PAT-14',
    related: ['design-pattern', 'strategy-pattern'],
  },
  {
    id: 'observer-pattern',
    term: 'Observer pattern',
    aliases: ['observer', 'publish-subscribe'],
    definition:
      'A design pattern in which objects subscribe to an object that changes, through one small interface, so that it can tell all of them about each change without knowing what they are. In C++, each subscription is best held by an RAII handle that unsubscribes when it is destroyed.',
    definedIn: 'PAT-19',
    related: ['design-pattern', 'raii', 'weak-ptr'],
  },
  {
    id: 'mediator-pattern',
    term: 'Mediator pattern',
    aliases: ['mediator'],
    definition:
      "A design pattern in which a set of objects (colleagues) talk to one object that coordinates them, instead of holding links to each other, so the rules about who affects whom live in one place. A mediator that also does the colleagues' own work becomes a god class.",
    definedIn: 'PAT-17',
    related: ['design-pattern', 'observer-pattern', 'god-class'],
  },
  {
    id: 'strategy-pattern',
    term: 'Strategy pattern',
    aliases: ['strategy'],
    definition:
      'A design pattern in which a class delegates one job that can be done in several ways to an object it holds through a common interface, so the way can be chosen, or changed, without editing the class.',
    definedIn: 'PAT-21',
    related: ['design-pattern', 'template-method-pattern'],
  },
  {
    id: 'stress-test',
    term: 'Stress test',
    aliases: ['stress testing'],
    definition:
      'A test that runs many threads doing many operations on shared code, often repeatedly, and checks what must be true however the threads were interleaved, such as every item arriving exactly once. It can find interleavings nobody thought of, but only those that happen to occur, and a failure may show up as a hang or a wrong count rather than a precise message.',
    definedIn: 'TST-04',
    related: ['data-race', 'race-condition', 'flaky-test'],
  },
  {
    id: 'template-method-pattern',
    term: 'Template Method pattern',
    aliases: ['template method'],
    definition:
      'A design pattern in which a base-class function fixes the steps of an algorithm and their order, and derived classes supply only the steps that differ. It has nothing to do with C++ templates.',
    definedIn: 'PAT-22',
    related: ['design-pattern', 'non-virtual-interface', 'strategy-pattern'],
  },
  {
    id: 'struct-of-arrays',
    term: 'Struct of arrays',
    aliases: ['SoA', 'array of structs', 'AoS'],
    definition:
      'A data layout that stores each field of many objects in its own array, so a loop that uses a few fields reads only those arrays. Its opposite, an array of structs, stores whole objects one after another. Struct of arrays needs a class to keep the arrays the same length.',
    definedIn: 'ADV-11',
    related: ['cache-locality', 'invariant'],
  },
  {
    id: 'tell-dont-ask',
    term: "Tell, don't ask",
    aliases: ['tell dont ask'],
    definition:
      'A design guideline: instead of asking an object for its data and deciding for it, tell the object what you want and let it apply its own rules. Queries are still fine when the caller only needs the answer for itself.',
    definedIn: 'MOD-11',
    related: ['encapsulation', 'responsibility'],
  },
  {
    id: 'test-double',
    term: 'Test double',
    aliases: ['fake', 'spy', 'stub', 'mock'],
    definition:
      'An object that stands in for a real collaborator in a test. A fake is a simple working version (a clock that moves only when told); a spy records how it was used; a stub returns fixed answers; a mock checks expected calls.',
    definedIn: 'PRN-07',
    related: ['dependency-injection', 'seam'],
  },
  {
    id: 'time-to-live',
    term: 'Time to live',
    aliases: ['TTL'],
    definition:
      'How long a cached copy may be served after it was stored. When a cache cannot hear about every change to its source, the time to live is the bound on how old an answer can be. Measure it with a steady clock.',
    definedIn: 'ADV-10',
    related: ['cache-invalidation'],
  },
  {
    id: 'traceability',
    term: 'Traceability',
    definition:
      'Keeping links from each requirement to the design elements that implement it and the tests that check it, so that you can find untested requirements, code no requirement asks for, and the rework a change causes.',
    definedIn: 'REQ-10',
    related: ['acceptance-criterion', 'functional-requirement'],
  },
  {
    id: 'trust-boundary',
    term: 'Trust boundary',
    aliases: ['security boundary'],
    definition:
      'A place where data or control passes from a source that is trusted less, such as the network, a user, or a file others can write, to code that is trusted more. The code at the boundary must assume the input is hostile: it bounds every read, limits sizes before using them, accepts only what an allow-list permits, and fails closed; code behind it may then rely on what was checked.',
    definedIn: 'ADV-16',
    related: ['observability', 'composition-root'],
  },
  {
    id: 'type-erasure',
    term: 'Type erasure',
    aliases: ['type-erased'],
    definition:
      'Hiding the concrete type of an object behind one ordinary type that offers a fixed set of operations, so that values of unrelated types can be stored and used together without a common base class. std::function is an example: it can hold any callable with the right signature. Inside, the wrapper usually holds a private interface and a template that adapts each stored type to it.',
    definedIn: 'ADV-13',
    related: ['polymorphism', 'value-semantics', 'adapter-pattern', 'interface'],
  },

  {
    id: 'undefined-behaviour',
    term: 'Undefined behaviour',
    aliases: ['UB', 'undefined behavior'],
    definition:
      'An operation for which the C++ standard places no requirements on the result, such as reading a destroyed object or a data race. The program may appear to work, crash, or behave unpredictably.',
    definedIn: 'CPP-02',
    related: ['dangling-reference', 'data-race'],
  },
  {
    id: 'unique-ptr',
    term: 'std::unique_ptr',
    aliases: ['unique_ptr', 'unique pointer'],
    definition:
      'A smart pointer that is the single owner of an object and deletes it when the unique_ptr is destroyed. It can be moved but not copied, which makes ownership transfer explicit.',
    definedIn: 'CPP-07',
    related: ['shared-ptr', 'ownership', 'raii'],
  },
  {
    id: 'use-case',
    term: 'Use case',
    definition:
      'A description of how an actor uses the system to reach a goal, including the main steps and the alternative and failure paths.',
    definedIn: 'REQ-06',
    related: ['acceptance-criterion', 'functional-requirement'],
  },
  {
    id: 'user-story',
    term: 'User story',
    definition:
      'A short statement of what someone needs and why, in the form "As a role, I want something, so that benefit". It is a placeholder for a conversation; its acceptance criteria make it precise.',
    definedIn: 'REQ-06',
    related: ['use-case', 'acceptance-criterion'],
  },
  {
    id: 'value-object',
    term: 'Value object',
    definition:
      'A domain object defined only by its values, with no identity of its own, such as an amount of money or a date range. Value objects are often immutable and compared by value.',
    definedIn: 'MOD-02',
    related: ['entity', 'equality-operator'],
  },
  {
    id: 'value-semantics',
    term: 'Value semantics',
    definition:
      'A type has value semantics when copying an object produces a new, independent object: changing the copy does not change the original. Most standard library types, such as std::string and std::vector, behave this way.',
    definedIn: 'CPP-03',
    related: ['object-slicing', 'value-object'],
  },
  {
    id: 'virtual-destructor',
    term: 'Virtual destructor',
    definition:
      'A destructor declared virtual in a base class, so that deleting a derived object through a base pointer runs the derived destructor. Without it, such a deletion is undefined behaviour.',
    definedIn: 'CPP-10',
    related: ['interface', 'undefined-behaviour'],
  },
  {
    id: 'weak-ptr',
    term: 'std::weak_ptr',
    aliases: ['weak_ptr'],
    definition:
      'A non-owning observer of an object managed by std::shared_ptr. It must be converted with lock() before use, which fails safely if the object is gone; it is used to break ownership cycles.',
    definedIn: 'CPP-07',
    related: ['shared-ptr'],
  },
  {
    id: 'aggregate',
    term: 'Aggregate',
    aliases: ['aggregate root'],
    definition:
      "In domain-driven design, a cluster of entities and value objects that is changed only through one root object, which keeps the cluster's invariants true. Other code holds a reference or an ID to the root, never to the parts inside it.",
    definedIn: 'ARC-09',
    related: ['entity', 'value-object', 'invariant'],
  },
  {
    id: 'borrow',
    term: 'Borrow',
    aliases: ['borrowed reference', 'borrowed pointer', 'non-owning reference'],
    definition:
      "Using an object through a reference or raw pointer without owning it. A borrow is safe only while the owner keeps the object alive, so this site's rule is: borrow, use, drop, then change.",
    definedIn: 'ADV-01',
    related: ['ownership', 'lifetime', 'dangling-reference'],
  },
  {
    id: 'class-diagram',
    term: 'Class diagram',
    aliases: ['UML class diagram'],
    definition:
      'A UML diagram that shows types, their important members, and the relationships between them, such as inheritance, ownership, and use. It shows structure, not the order in which things happen.',
    definedIn: 'MOD-08',
    related: ['sequence-diagram'],
  },
  {
    id: 'condition-variable',
    term: 'Condition variable',
    aliases: ['std::condition_variable', 'condition_variable'],
    definition:
      'A C++ synchronization object that lets a thread sleep until another thread changes some shared state and notifies it. It is always used with a mutex and a condition that the waiting thread checks again after it wakes.',
    definedIn: 'ADV-05',
    related: ['mutex', 'data-race'],
  },
  {
    id: 'cpp-concept',
    term: 'Concept (C++20)',
    aliases: ['C++20 concept', 'requires clause', 'requires-expression'],
    definition:
      'A named, compile-time requirement on template arguments, such as a sink type that must have a write function. A constrained template rejects a type that does not satisfy its concept where the type is chosen, with a message that names the broken rule.',
    definedIn: 'ADV-12',
    related: ['policy-based-design', 'polymorphism'],
  },
  {
    id: 'exception-safety-guarantees',
    term: 'Exception safety guarantees',
    aliases: ['strong guarantee', 'basic guarantee', 'no-throw guarantee', 'nothrow guarantee'],
    definition:
      'Promises about the state a function leaves behind when it throws. The basic guarantee keeps invariants and leaks nothing; the strong guarantee also leaves the state unchanged, as if the call never happened; the no-throw guarantee means the function does not throw at all.',
    definedIn: 'ADV-02',
    related: ['invariant', 'raii', 'noexcept'],
  },
  {
    id: 'fuzzing',
    term: 'Fuzzing',
    aliases: ['fuzzer', 'fuzz testing', 'libFuzzer'],
    definition:
      'Testing by feeding a program large numbers of generated inputs, usually changed little by little from inputs that reached new code, and watching for crashes or sanitizer reports. A clean fuzzing run is evidence, not proof.',
    definedIn: 'ADV-16',
    related: ['sanitizer', 'trust-boundary'],
  },
  {
    id: 'hexagonal-architecture',
    term: 'Hexagonal architecture',
    aliases: ['ports and adapters', 'port', 'adapter (architecture)'],
    definition:
      'An architecture in which the application core defines interfaces, called ports, for what it needs from the outside world, and adapters at the edge implement them for a database, a network, or a test. The core depends on no technology.',
    definedIn: 'ARC-04',
    related: ['dependency-inversion', 'application-architecture'],
  },
  {
    id: 'lru',
    term: 'LRU (least recently used)',
    aliases: ['least recently used', 'LRU cache'],
    definition:
      'An eviction rule for a cache with a size limit: when the cache is full, it removes the entry that was used longest ago. It is cheap to run with a list and a hash map, but a single scan of many keys can push out every useful entry.',
    definedIn: 'CS-05',
    related: ['cache-invalidation', 'time-to-live'],
  },
  {
    id: 'mutation-testing',
    term: 'Mutation testing',
    aliases: ['mutant', 'mutation check', 'equivalent mutant'],
    definition:
      'Checking tests by making small deliberate changes to the code, called mutants, one at a time, and seeing whether some test fails. A mutant no test notices shows a gap in the tests, unless it is an equivalent mutant that does not change what the program does.',
    definedIn: 'TST-05',
    related: ['test-double', 'characterization-test'],
  },
  {
    id: 'mutex',
    term: 'Mutex',
    aliases: ['std::mutex', 'lock'],
    definition:
      'A synchronization object that only one thread at a time can hold, so the code that runs while holding it never overlaps with another thread doing the same. In C++ it is usually locked through an RAII guard such as std::lock_guard or std::scoped_lock, so it is released even when an exception is thrown.',
    definedIn: 'ADV-05',
    related: ['data-race', 'deadlock', 'condition-variable'],
  },
  {
    id: 'noexcept',
    term: 'noexcept',
    aliases: ['noexcept specifier'],
    definition:
      'A C++ specifier that promises a function does not throw. If it throws anyway, the program ends. When a std::vector grows, it moves its elements only if their move constructor is noexcept (or the type cannot be copied) and copies them otherwise, so it matters for performance as well as for safety.',
    definedIn: 'CPP-08',
    related: ['move-semantics', 'exception-safety-guarantees'],
  },
  {
    id: 'optional',
    term: 'std::optional',
    aliases: ['optional'],
    definition:
      'A C++17 type that holds either a value or nothing. It is the usual return type for a lookup that may find nothing, when that absence is normal and needs no reason.',
    definedIn: 'CPP-14',
    related: ['variant'],
  },
  {
    id: 'repository',
    term: 'Repository',
    aliases: ['repository pattern'],
    definition:
      'An interface that lets domain code store and find aggregates as if they were in a collection, without knowing how they are stored. A test can use an in-memory version, and the real one talks to a database.',
    definedIn: 'ARC-10',
    related: ['aggregate', 'hexagonal-architecture'],
  },
  {
    id: 'sanitizer',
    term: 'Sanitizer',
    aliases: [
      'AddressSanitizer',
      'UndefinedBehaviorSanitizer',
      'ThreadSanitizer',
      'ASan',
      'UBSan',
      'TSan',
    ],
    definition:
      'A compiler option that adds run-time checks to a program and reports a class of bugs when a run hits them: AddressSanitizer for bad memory access and use after free, UndefinedBehaviorSanitizer for many kinds of undefined behaviour, ThreadSanitizer for data races. It finds a bug only on a path the run takes.',
    definedIn: 'CPP-15',
    related: ['undefined-behaviour', 'data-race', 'fuzzing'],
  },
  {
    id: 'sequence-diagram',
    term: 'Sequence diagram',
    aliases: ['UML sequence diagram'],
    definition:
      'A UML diagram that shows objects as columns and the calls between them, in time order from top to bottom. It is useful for one scenario, including failures, not for the whole design.',
    definedIn: 'MOD-09',
    related: ['class-diagram', 'use-case'],
  },
  {
    id: 'state-machine',
    term: 'State machine',
    aliases: ['finite state machine', 'state diagram'],
    definition:
      'A model in which an object is in exactly one of a fixed set of states, and named events move it from one state to another. Writing down the states and allowed moves makes illegal moves visible and testable.',
    definedIn: 'MOD-10',
    related: ['state-pattern', 'variant', 'invariant'],
  },
  {
    id: 'strong-type',
    term: 'Strong type',
    aliases: ['strong typedef', 'named type'],
    definition:
      'A small wrapper type, such as a meter ID or an amount in cents, used instead of a bare int or string, so the compiler rejects values passed in the wrong place or mixed by mistake.',
    definedIn: 'ADV-03',
    related: ['value-object'],
  },
  {
    id: 'variant',
    term: 'std::variant',
    aliases: ['variant'],
    definition:
      'A C++17 type that holds exactly one value from a fixed list of types at a time, and knows which one it holds. With std::visit, the compiler can check that every alternative is handled.',
    definedIn: 'ADV-04',
    related: ['optional', 'state-machine', 'double-dispatch'],
  },
];

export function glossaryEntry(id: string): GlossaryEntry | undefined {
  return glossary.find((e) => e.id === id);
}
