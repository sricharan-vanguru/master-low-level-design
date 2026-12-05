// PRC-11 design-readiness checklist. Groups follow the stages of the design
// workflow (ORI-03, CS-00). Each item is something the reader can do and
// check, with the lesson section that teaches it.
import type { Checklist } from '../../lib/checklist.ts';

export const designReadinessChecklist: Checklist = {
  id: 'design-readiness',
  groups: [
    {
      id: 'requirements',
      title: 'Requirements and clarification',
      items: [
        {
          id: 'req-questions',
          statement:
            'Given a vague request of a few sentences, I can write clarification questions that cover actors, scope, rules, volume and timing, and failure, and say which two or three would change the design most.',
          check:
            'Take one request from the requirement-discovery exercises, write your questions in ten minutes, then compare with the model answer. For each question, write what you would build differently for two different answers. A question where both answers lead to the same design is not one of your top three.',
          lesson: {
            pageId: 'REQ-02',
            route: '/requirements/clarification-questions/#step-4-rank-questions-by-design-impact',
            label:
              'From vague statements to clarification questions: rank questions by design impact',
          },
        },
        {
          id: 'req-scope',
          statement:
            'I write an out-of-scope list next to the requirements, and for each excluded item I can say whether the design meets it at all, for example behind an interface with a stand-in.',
          check:
            'Look at your last design. If there is no written out-of-scope list, mark this "not yet". If there is one, check that each entry says what the design does at that boundary.',
          lesson: {
            pageId: 'REQ-03',
            route: '/requirements/scope/#writing-the-scope',
            label: 'Stakeholders, goals, scope, and exclusions: writing the scope',
          },
        },
        {
          id: 'req-assumptions',
          statement:
            'When nobody can answer a question, I write the gap down as an assumption, with what it affects, how risky it is, and how it will be checked, instead of deciding it silently.',
          check:
            'Reread a design you wrote and underline every number or rule that nobody gave you. Each one should appear in a written list of assumptions.',
          lesson: {
            pageId: 'REQ-05',
            route: '/requirements/assumptions/#the-assumption-register',
            label: 'Assumptions versus confirmed requirements: the assumption register',
          },
        },
        {
          id: 'req-acceptance',
          statement:
            'I can write acceptance criteria in Given / When / Then form with concrete values, so that someone else could write the test from the criterion alone.',
          check:
            'Give one of your criteria to another person, or reread it a day later. If they would have to ask what "valid", "quickly", or "the right amount" means, the criterion is not yet testable.',
          lesson: {
            pageId: 'REQ-06',
            route: '/requirements/use-cases/#acceptance-criteria-given--when--then',
            label: 'Use cases, user stories, and acceptance criteria: Given / When / Then',
          },
        },
        {
          id: 'req-nfr',
          statement:
            'I can state at least one non-functional requirement as a measurable target, with a number, a unit, and the conditions it applies under, rather than "fast" or "scalable".',
          check:
            'Write one for your current problem. Could a test or a measurement say whether it is met? If not, it is still a wish.',
          lesson: {
            pageId: 'REQ-04',
            route:
              '/requirements/functional-and-non-functional/#writing-non-functional-requirements',
            label:
              'Functional and non-functional requirements: writing non-functional requirements',
          },
        },
      ],
    },
    {
      id: 'modelling',
      title: 'Domain modelling',
      items: [
        {
          id: 'mod-nouns',
          statement:
            'From a written problem, I can list the nouns and decide for each one whether it becomes a class, a data member, a value type, or nothing, with a reason for each decision.',
          check:
            'Do this for one case-study request before reading the study, then compare your list with its class outline. Look at the nouns you dropped or promoted differently, and whether you can defend the difference.',
          lesson: {
            pageId: 'MOD-11',
            route: '/modeling/finding-classes/#step-2-decide-what-each-noun-becomes',
            label:
              'Finding classes, data members, and member functions: decide what each noun becomes',
          },
        },
        {
          id: 'mod-kinds',
          statement:
            'I can say which of my types are entities (identity that lasts through change), which are value objects (equal when their values are equal), and which are domain services, and my value objects check their values when they are constructed.',
          check:
            'For each class in a design, write "entity", "value", or "service" next to it. If you cannot decide for one of them, or a value object can be built with an invalid value, mark this "sometimes" or "not yet".',
          lesson: {
            pageId: 'MOD-02',
            route: '/modeling/entities-values-services/#the-three-kinds-at-a-glance',
            label: 'Entities, value objects, and services: the three kinds at a glance',
          },
        },
        {
          id: 'mod-relationships',
          statement:
            'For every line in my class sketch, I can say which relationship it is (composition, aggregation, association, dependency, or inheritance) and what that means for who creates and destroys the objects.',
          check:
            'Label every line in one of your sketches. For each composition, point to the C++ member that owns the part.',
          lesson: {
            pageId: 'MOD-04',
            route: '/modeling/relationships/#the-five-relationships',
            label: 'Relationships between classes: the five relationships',
          },
        },
        {
          id: 'mod-multiplicity',
          statement:
            'I can turn "exactly one", "zero or one", and "many" into C++ member types (a value or reference, `std::optional`, a container) and explain each choice.',
          check:
            'Pick three relationships from a design and write the member declaration for each without looking anything up. Then check them against the table in the lesson.',
          lesson: {
            pageId: 'MOD-05',
            route: '/modeling/multiplicity-and-lifecycle/#from-multiplicity-to-c-type',
            label: 'Multiplicity and lifecycle: from multiplicity to C++ type',
          },
        },
        {
          id: 'mod-trace',
          statement:
            'Before writing code, I trace one main scenario through my classes, call by call, and use the trace to find missing data or a missing responsibility.',
          check:
            'Write the trace as a numbered list of calls for one use case. If you have never found a gap this way, either the trace was too vague or you have not yet tried it.',
          lesson: {
            pageId: 'MOD-11',
            route: '/modeling/finding-classes/#check-1-trace-one-scenario',
            label: 'Finding classes, data members, and member functions: trace one scenario',
          },
        },
      ],
    },
    {
      id: 'responsibilities',
      title: 'Responsibilities and boundaries',
      items: [
        {
          id: 'resp-one-sentence',
          statement:
            'For each class, I can state its responsibility in one sentence without "and", and name what it knows and which classes it works with.',
          check:
            'Write a CRC card (class, responsibilities, collaborators) for each class in one design. A card that needs "and" or "manages" in its first line is a candidate to split or rename.',
          lesson: {
            pageId: 'MOD-01',
            route: '/modeling/responsibilities/#crc-cards',
            label: 'Objects, responsibilities, and collaborations: CRC cards',
          },
        },
        {
          id: 'resp-rule-home',
          statement:
            'I put each rule in the class that holds the data the rule needs, and for every business rule I can point to the one place in the code that enforces it.',
          check:
            'List the business rules of one design. Next to each, write the single class and function that enforces it. Two places for one rule, or a rule enforced by a caller, is a gap.',
          lesson: {
            pageId: 'MOD-01',
            route: '/modeling/responsibilities/#give-each-responsibility-to-the-object-that-knows',
            label:
              'Objects, responsibilities, and collaborations: give each responsibility to the object that knows',
          },
        },
        {
          id: 'resp-actors',
          statement:
            'When a class changes for more than one reason, I can name the role or person behind each reason and decide whether splitting the class helps or only adds files.',
          check:
            'For a large class you have written, write next to each public member who would ask for it to change. Then decide, with a reason, whether to split.',
          lesson: {
            pageId: 'PRN-08',
            route: '/principles/srp/#step-1-name-the-actor-behind-every-member',
            label: 'The Single Responsibility Principle: name the actor behind every member',
          },
        },
        {
          id: 'resp-boundaries',
          statement:
            'I keep storage, clocks, networks, and other outside details behind interfaces that the core of the design owns, and I can name the one place where the real implementations are chosen and connected.',
          check:
            'Check the `#include` lines of your core classes: none should name a database, file, or network library. Then find the function (often `main`) that creates the real implementations.',
          lesson: {
            pageId: 'PRN-12',
            route: '/principles/dip/#where-should-an-interface-live',
            label: 'The Dependency Inversion Principle: where should an interface live?',
          },
        },
      ],
    },
    {
      id: 'ownership',
      title: 'C++ ownership and lifetimes',
      items: [
        {
          id: 'own-signatures',
          statement:
            'For every pointer, reference, and smart-pointer member and parameter in my design, I can say who owns the object and what makes sure it lives long enough.',
          check:
            'Go through the class declarations of one design and write "owns" or "observes" next to each such member and parameter. For each observer, write which owner keeps the object alive and why it outlives the observer.',
          lesson: {
            pageId: 'CPP-05',
            route: '/cpp/references-pointers-ownership/#reading-ownership-from-signatures',
            label:
              'References, pointers, and explicit ownership: reading ownership from signatures',
          },
        },
        {
          id: 'own-smart-pointers',
          statement:
            'I hold members by value by default, use `std::unique_ptr` for one owner of a heap object, and can justify every `std::shared_ptr` by naming the owners that really share it.',
          check:
            'Search one of your projects for `shared_ptr`. For each use, name the two or more owners whose lifetimes are independent. If you cannot, it is probably a single owner.',
          lesson: {
            pageId: 'CPP-07',
            route: '/cpp/smart-pointers/#when-to-use-each',
            label: 'Smart pointers: when to use each',
          },
        },
        {
          id: 'own-special-members',
          statement:
            'My classes follow the Rule of Zero unless they manage a resource directly, and for each class I can say whether copying and moving make sense and what the compiler generates.',
          check:
            'For each class in a design, write whether it should be copyable, movable, both, or neither. Then check that the members (for example a `std::unique_ptr`) give that result, or that the class says so with `= delete` or `= default`.',
          lesson: {
            pageId: 'CPP-09',
            route: '/cpp/rule-of-zero-and-five/#when-to-use-which-rule',
            label: 'The Rule of Zero and the Rule of Five: when to use which rule',
          },
        },
        {
          id: 'own-graph',
          statement:
            'I can draw my design’s ownership graph with "owns", "points to", and "names by id" edges, and say what happens to every reference to an object when that object is removed.',
          check:
            'Draw it for one case study you have done. Pick the object most likely to be removed and follow every edge that points to it.',
          lesson: {
            pageId: 'ADV-01',
            route: '/advanced/ownership-graphs/#step-1-draw-the-graph-with-three-kinds-of-edge',
            label: 'Ownership graphs and lifetime design: draw the graph with three kinds of edge',
          },
        },
        {
          id: 'own-dangling',
          statement:
            'I can spot a dangling observer: a reference, pointer, iterator, or `std::string_view` that is used after the object or container element it refers to is gone.',
          check:
            'Build your tests with AddressSanitizer at least once. Then review every function that returns a reference or a view and write how long the result stays valid.',
          lesson: {
            pageId: 'CPP-05',
            route:
              '/cpp/references-pointers-ownership/#dangling-when-an-observer-outlives-the-object',
            label:
              'References, pointers, and explicit ownership: when an observer outlives the object',
          },
        },
      ],
    },
    {
      id: 'errors',
      title: 'Error handling and invariants',
      items: [
        {
          id: 'err-invariants',
          statement:
            'For each important class, I can write down its invariants, show that the constructor makes them true, and show that every public member function keeps them true.',
          check:
            'Write the invariants as comments above the class. For each public member function, name the line that could break one and how the function prevents it.',
          lesson: {
            pageId: 'MOD-06',
            route: '/modeling/invariants/#step-1-write-the-invariants-down',
            label: 'Invariants and encapsulation: write the invariants down',
          },
        },
        {
          id: 'err-contract',
          statement:
            'For each function that can fail, I can state its failure contract: which failures it reports, how (an error value or an exception), and what state the object is in afterwards.',
          check:
            'Pick three functions that can fail and write the contract in one sentence each. If two similar functions report the same kind of failure in different ways without a reason, mark this "sometimes".',
          lesson: {
            pageId: 'CPP-14',
            route: '/cpp/errors-and-contracts/#every-function-that-can-fail-has-a-failure-contract',
            label:
              'Errors and failure contracts: every function that can fail has a failure contract',
          },
        },
        {
          id: 'err-scenarios',
          statement:
            'I can list the failure scenarios of the main use case, such as bad input, a missing item, a conflict, or an outside service that does not answer, and say what the system does in each.',
          check:
            'Write the list before you write the happy-path code. Each scenario should end up with a test named after it.',
          lesson: {
            pageId: 'REQ-08',
            route: '/requirements/invariants-and-failures/#listing-failure-scenarios',
            label: 'Invariants and failure scenarios: listing failure scenarios',
          },
        },
        {
          id: 'err-guarantees',
          statement:
            'I can say which exception-safety guarantee (basic, strong, or no-throw) each changing operation gives, and order its steps so that the guarantee holds if any step throws.',
          check:
            'For one operation that changes two or more members, number each step that can throw. For each, write the object’s state if it throws there.',
          lesson: {
            pageId: 'ADV-02',
            route: '/advanced/exception-safety/#the-three-guarantees',
            label: 'Exception safety and failure atomicity: the three guarantees',
          },
        },
      ],
    },
    {
      id: 'patterns',
      title: 'Patterns only where earned',
      items: [
        {
          id: 'pat-earned',
          statement:
            'Before using a design pattern, I can name the variation or change it handles in this problem, and the simpler option I compared it with, such as a function, an `enum class`, a `std::variant`, or a lambda.',
          check:
            'For each pattern in a design of yours, write one sentence: "This handles ..., which the requirements need because ...". If the sentence needs a future that nobody asked for, the pattern is not yet earned.',
          lesson: {
            pageId: 'PAT-30',
            route: '/patterns/pattern-or-not/#six-questions-to-ask-first',
            label:
              'Pattern, or a simple function, value type, or standard facility: six questions to ask first',
          },
        },
        {
          id: 'pat-remove',
          statement:
            'I can take a pattern out of a design when it is not earning its place, and say what the removal saves and what it would cost later.',
          check:
            'Try the exercises on the "Pattern or no pattern?" practice page, and check whether your answers name a cost on both sides.',
          lesson: {
            pageId: 'PAT-34',
            route: '/patterns/when-patterns-hurt/#step-1-question-each-pattern',
            label: 'When patterns hurt: question each pattern',
          },
        },
        {
          id: 'pat-wrong-fit',
          statement:
            'For the pattern I chose, I can describe a change to the requirements that would make it the wrong choice.',
          check: 'If you can only list benefits of your chosen pattern, mark this "not yet".',
          lesson: {
            pageId: 'PAT-34',
            route: '/patterns/when-patterns-hurt/#signs-of-overuse',
            label: 'When patterns hurt: signs of overuse',
          },
        },
      ],
    },
    {
      id: 'concurrency',
      title: 'Concurrency where relevant',
      note: 'If your design runs on one thread, say so in the design and skip this group; that statement is itself part of the design.',
      items: [
        {
          id: 'con-shared-state',
          statement:
            'I can say whether my design is used from more than one thread, and if so, list each piece of shared state, who writes and reads it, what it must agree with, and how it is protected.',
          check:
            'Make the table from the lesson for your design: data, written by, read by, must agree with, protection. A row with an empty "protection" column is a data race waiting to happen.',
          lesson: {
            pageId: 'ADV-05',
            route: '/advanced/thread-safety/#step-1-classify-the-shared-state',
            label: 'Thread safety and synchronization: classify the shared state',
          },
        },
        {
          id: 'con-contracts',
          statement:
            'I can write a thread-safety contract for each shared class, saying which calls may run at the same time, and I know that a sequence of safe calls is not safe as a whole.',
          check:
            'Find one place where your code reads a value and then acts on it in a second call. Is anything stopping another thread from changing it in between?',
          lesson: {
            pageId: 'ADV-05',
            route: '/advanced/thread-safety/#thread-safety-contracts',
            label: 'Thread safety and synchronization: thread-safety contracts',
          },
        },
        {
          id: 'con-locks',
          statement:
            'I can list every place that holds two locks at once and show that they are taken together or in a written order, and I do not call unknown code, such as callbacks, while holding a lock.',
          check:
            'Search your code for mutex locks and note which ones can be held at the same time. Run the tests under ThreadSanitizer, which reports lock-order problems even when nothing hangs.',
          lesson: {
            pageId: 'ADV-06',
            route: '/advanced/deadlocks/#step-1-list-every-place-that-holds-two-locks',
            label: 'Deadlocks and lock ordering: list every place that holds two locks',
          },
        },
        {
          id: 'con-shutdown',
          statement:
            'I can describe how every background thread in my design is stopped and joined, and what happens to work that is still queued at shutdown.',
          check:
            'Write a test that shuts the component down while work is queued. If you cannot say what the test should expect, the shutdown rule is not yet designed.',
          lesson: {
            pageId: 'ADV-07',
            route: '/advanced/async-cancellation-shutdown/#shutting-down',
            label: 'Asynchronous work, cancellation, and shutdown: shutting down',
          },
        },
      ],
    },
    {
      id: 'testing',
      title: 'Testing and acceptance criteria',
      items: [
        {
          id: 'tst-trace',
          statement:
            'I can map each requirement and acceptance criterion to at least one named test, and use the table to find requirements with no test and code that no requirement asks for.',
          check:
            'Build the traceability table for one design. Count the empty rows in both directions.',
          lesson: {
            pageId: 'REQ-10',
            route: '/requirements/traceability/#building-the-table',
            label: 'Traceability from requirement to test: building the table',
          },
        },
        {
          id: 'tst-levels',
          statement:
            'I can say which of my tests are unit, acceptance, contract, and integration tests, and test each rule at the lowest level that can check it.',
          check:
            'Label each test in one suite with its level. If most rules are only checked through the whole program, mark this "sometimes".',
          lesson: {
            pageId: 'TST-01',
            route: '/testing/strategy/#the-levels-of-testing',
            label: 'Testing strategy: the levels of testing',
          },
        },
        {
          id: 'tst-seams',
          statement:
            'I can point to the seams in my design where a test replaces time, files, or outside services, choose a fake, stub, spy, or mock for each, and prefer checking results over checking calls.',
          check:
            'For one test with a double, ask: if the code reached the same result by different calls, would this test fail? If yes, it checks how, not what.',
          lesson: {
            pageId: 'TST-02',
            route: '/testing/test-doubles-and-seams/#seams-where-a-test-can-change-the-behaviour',
            label:
              'Test doubles, seams, and designing for testability: where a test can change the behaviour',
          },
        },
        {
          id: 'tst-deterministic',
          statement:
            'My tests give the same result on every run: they do not depend on the real clock, unseeded randomness, thread timing, or the order the tests run in.',
          check:
            'Run the suite many times in a row and in random order if your test runner supports it. Any test that sometimes fails points to a hidden dependency.',
          lesson: {
            pageId: 'TST-01',
            route: '/testing/strategy/#keeping-tests-deterministic',
            label: 'Testing strategy: keeping tests deterministic',
          },
        },
      ],
    },
    {
      id: 'change',
      title: 'Change and extension',
      items: [
        {
          id: 'chg-impact',
          statement:
            'Given a changed requirement, I can list which classes change, which stay the same, and why, before I edit any code.',
          check:
            'Take the "When the requirements change" section of a case study, write your list first, then compare it with the study.',
          lesson: {
            pageId: 'TST-06',
            route: '/testing/design-evolution/#a-routine-for-each-change',
            label: 'Incremental design evolution: a routine for each change',
          },
        },
        {
          id: 'chg-two-answers',
          statement:
            'I can show how two different answers to one clarification question lead to two different designs, and say what stays the same in both.',
          check:
            'Pick your most important clarification question and sketch both designs in outline. If they come out the same, the question did not matter as much as you thought.',
          lesson: {
            pageId: 'REQ-11',
            route: '/requirements/answers-change-design/#the-comparison',
            label: 'How answers change the design: the comparison',
          },
        },
        {
          id: 'chg-extension-points',
          statement:
            'I add an extension point only for a change that has happened or is clearly expected, and I can say what my design is not closed against.',
          check:
            'For each interface with one implementation in your design, name the second implementation that someone has asked for. If there is none, ask whether the interface is needed yet, for example as a test seam.',
          lesson: {
            pageId: 'PRN-09',
            route: '/principles/ocp/#what-this-design-is-not-closed-against',
            label: 'The Open/Closed Principle: what this design is not closed against',
          },
        },
        {
          id: 'chg-prepare',
          statement:
            'Before a change, I can make a preparing refactoring with all tests still passing, and then make the change as a separate step.',
          check:
            'In your next change, commit or save the refactoring separately and run the tests between the two steps. If the tests had to change during the refactoring, it was not only a refactoring.',
          lesson: {
            pageId: 'TST-06',
            route: '/testing/design-evolution/#the-preparing-refactoring',
            label: 'Incremental design evolution: the preparing refactoring',
          },
        },
      ],
    },
  ],
};
