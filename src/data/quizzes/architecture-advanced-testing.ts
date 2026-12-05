// PRC-04: concept quiz on the architecture (ARC-*), advanced design (ADV-*),
// and testing (TST-*) sections. Every question and explanation restates what
// the linked lesson section says; when a lesson changes, check the matching
// question here. Concurrency, ownership, and exception-safety answers follow
// the lessons strictly.
import type { Quiz } from '../../lib/quiz.ts';

export const architectureAdvancedTestingQuiz: Quiz = {
  id: 'architecture-advanced-testing',
  title: 'Architecture, advanced design, and testing',
  questions: [
    {
      id: 'q01',
      kind: 'fact',
      select: 'one',
      prompt:
        'A request asks to enrol a student in a fourth course, and the rule is at most three courses per student. Where does this check live, and how is the refusal reported?',
      lesson: {
        pageId: 'ARC-12',
        route:
          '/architecture/api-contracts-and-validation/#step-1-classify-each-check-by-what-it-needs',
        label: 'API contracts and validation placement: classify each check by what it needs',
      },
      options: [
        {
          id: 'a',
          text: 'In the domain, called by the application service; reported as 409, refused',
          correct: true,
          explanation:
            'Right. The check needs stored data (the student’s current courses) and the domain’s rule. The request is fine in itself but refused given what is stored, which is a 409.',
        },
        {
          id: 'b',
          text: 'At the boundary, reported as 400 with a field problem',
          correct: false,
          explanation:
            'The boundary has only the request. A check’s home is the first place that has everything it needs, and this one needs stored data.',
        },
        {
          id: 'c',
          text: 'In the application service, reported as 404, not found',
          correct: false,
          explanation:
            'A 404 is for an id that names nothing stored. The student and the courses exist; the enrolment is refused.',
        },
      ],
    },
    {
      id: 'q02',
      kind: 'fact',
      select: 'one',
      prompt:
        'The billing relay charges an account in billing’s store (transaction 1), then removes the message from the enrollment outbox (transaction 2). The two stores share no transaction. Transaction 2 fails. What does the lesson’s design leave, and what happens next?',
      lesson: {
        pageId: 'ARC-14',
        route: '/architecture/transaction-boundaries/#the-outbox-and-the-relay',
        label: 'Transaction and persistence boundaries: the outbox and the relay',
      },
      options: [
        {
          id: 'a',
          text: 'The charge is kept and the message is still first in the outbox; on the next delivery, billing ignores the repeat and the message is removed',
          correct: true,
          explanation:
            'Right. The order is chosen so that any failure leaves the message in the outbox, so it is delivered at least once. Billing’s charge ignores a repeat, so delivering twice charges once.',
        },
        {
          id: 'b',
          text: 'Both changes are undone together, because the relay runs them as one transaction',
          correct: false,
          explanation:
            'The two stores share no transaction, so there is no moment at which both changes are kept together. That is why the relay needs two.',
        },
        {
          id: 'c',
          text: 'The student is charged twice when the message is delivered again',
          correct: false,
          explanation:
            'The message is delivered again, but billing ignores a message it has already handled. Without that, this failure would charge twice.',
        },
        {
          id: 'd',
          text: 'The message is lost, so the charge has no matching record',
          correct: false,
          explanation:
            'The message is removed only after billing has committed, and only by a transaction that succeeds. A failure in either transaction leaves it in the outbox.',
        },
      ],
    },
    {
      id: 'q03',
      kind: 'fact',
      select: 'many',
      prompt:
        'In the hexagonal version, the store port’s `find` returns `std::optional<domain::Course>`, a copy, instead of a pointer into the store. Which of these does the lesson give as reasons or consequences? Choose all that apply.',
      lesson: {
        pageId: 'ARC-04',
        route: '/architecture/hexagonal/#why-the-store-hands-out-copies',
        label: 'Hexagonal architecture: why the store hands out copies',
      },
      options: [
        {
          id: 'a',
          text: 'A database cannot hand out pointers into its tables',
          correct: true,
          explanation:
            'Right. A port that returned `Course*` could only be implemented by an adapter that keeps every course in memory, and it would quietly promise that the pointer stays valid.',
        },
        {
          id: 'b',
          text: '`save` gives the store a moment at which it knows something changed',
          correct: true,
          explanation:
            'Right. With a pointer, the core would change the stored course directly, and a database adapter would have no moment at which to write it.',
        },
        {
          id: 'c',
          text: 'A use case that forgets to call `save` loses its change silently, and only a test catches it',
          correct: true,
          explanation: 'Right. This is one of the costs the lesson lists for handing out copies.',
        },
        {
          id: 'd',
          text: 'Copies stop two callers from overwriting each other’s changes to the same course',
          correct: false,
          explanation:
            'They do not. Two callers that each find, change, and save the same course can overwrite each other’s change; copies alone do not prevent it.',
        },
      ],
    },
    {
      id: 'q04',
      kind: 'judgement',
      select: 'one',
      prompt:
        'A small program builds a handful of objects. No adapter is chosen at run time, and the tests build small parts with fakes, never the whole graph. How should the objects be wired?',
      lesson: {
        pageId: 'ARC-13',
        route: '/architecture/composition-root/#when-main-is-enough-and-when-it-is-not',
        label: 'Dependency injection and composition roots: when main is enough',
      },
      options: [
        {
          id: 'a',
          text: 'As local variables in `main`, passed to each other’s constructors',
          correct: true,
          explanation:
            'Defensible, and nothing more is needed. With a handful of objects, no run-time choices, and no need to build the graph anywhere else, `main` is the composition root.',
        },
        {
          id: 'b',
          text: 'In an `App` class that owns the whole graph',
          correct: false,
          explanation:
            'An `App` class earns its place when tests need the same graph that `main` builds, adapters are chosen from configuration, the program needs more than one graph, or the declarations need a place of their own. None applies, so it would be a class with one user and nothing to hide.',
        },
        {
          id: 'c',
          text: 'With a dependency injection container',
          correct: false,
          explanation:
            'C++ rarely needs one: a constructor call is the injection, and the compiler checks every argument. A container is worth considering for graphs built from configuration files or plug-ins, or large graphs with many scoped lifetimes.',
        },
        {
          id: 'd',
          text: 'With a service locator that each class asks for its collaborators',
          correct: false,
          explanation:
            'That hides the dependencies: a test that forgets to register one fails at run time, not when compiling, and tests in one process share the registry.',
        },
      ],
    },
    {
      id: 'q05',
      kind: 'fact',
      select: 'many',
      prompt:
        'Which of these does the lesson say are expensive to add later, and so worth doing early even if the first version barely needs them? Choose all that apply.',
      lesson: {
        pageId: 'ARC-15',
        route: '/architecture/choosing/#step-2-justify-every-added-part',
        label: 'Choosing an architecture from requirements: justify every added part',
      },
      options: [
        {
          id: 'a',
          text: 'Keeping rules out of the console',
          correct: true,
          explanation: 'Right. Moving rules out later means changing everything around them.',
        },
        {
          id: 'b',
          text: 'A stored data format that other people build against',
          correct: true,
          explanation:
            'Right. Anything other people build against, such as a published interface or a stored data format, is expensive to change once they depend on it.',
        },
        {
          id: 'c',
          text: 'An interface in front of one class',
          correct: false,
          explanation:
            'This is cheap to add when the requirement arrives, so wait for it. An interface without variation, and without a test that needs a substitute, only costs.',
        },
        {
          id: 'd',
          text: 'A second module split from the first, in code kept free of dependency cycles',
          correct: false,
          explanation:
            'Also cheap to add later, provided the code was kept free of dependency cycles.',
        },
      ],
    },
    {
      id: 'q06',
      kind: 'judgement',
      select: 'one',
      prompt:
        'An internal tool is used only by the team that writes it. It stores exactly the settings it shows, and the settings have no rules. How many types should represent a settings record?',
      lesson: {
        pageId: 'ARC-11',
        route: '/architecture/dtos-and-domain-objects/#when-one-type-is-enough',
        label: 'DTOs, domain objects, and persistence records: when one type is enough',
      },
      options: [
        {
          id: 'a',
          text: 'One struct, read, shown, and saved as it is',
          correct: true,
          explanation:
            'Defensible, and the simplest. The shapes are the same and change together, and data with no rules has no domain object to protect. Split later, at the boundary that starts changing for its own reasons.',
        },
        {
          id: 'b',
          text: 'Three: a client shape, a domain object, and a stored record, with mappings between them',
          correct: false,
          explanation:
            'The lesson says such a tool gains nothing from three copies of one struct, and the mappings cost code that must be kept in step.',
        },
        {
          id: 'c',
          text: 'A domain class with private members and getters, plus a separate stored record',
          correct: false,
          explanation:
            'A domain object exists to guard rules. With no rules, private members and getters protect nothing.',
        },
      ],
    },
    {
      id: 'q07',
      kind: 'fact',
      select: 'one',
      prompt:
        'Each section of a document owns its paragraphs through `std::unique_ptr`. A comment refers to one paragraph. The paragraph can be deleted while the comment exists, and the comment should find that out the next time it is used. What should the comment hold?',
      lesson: {
        pageId: 'ADV-01',
        route: '/advanced/ownership-graphs/#choosing-the-kind-of-reference',
        label: 'Ownership graphs and lifetime design: choosing the kind of reference',
      },
      options: [
        {
          id: 'a',
          text: 'A `ParagraphId`, looked up in the document when it is used',
          correct: true,
          explanation:
            'Right. An id plus a lookup fits when the target may go first and the source should find out. It keeps the paragraph’s single owner, and it can be saved to a file. Its cost is a lookup each time.',
        },
        {
          id: 'b',
          text: 'A `const Paragraph*`',
          correct: false,
          explanation:
            'A raw pointer fits only when the target outlives the source. Here it would dangle silently when the paragraph is deleted, and using it would be undefined behaviour.',
        },
        {
          id: 'c',
          text: 'A `std::weak_ptr<Paragraph>`',
          correct: false,
          explanation:
            'It would detect the deletion, but only if every paragraph were owned through `std::shared_ptr`, which says a paragraph may have many owners when it has one. Use `std::weak_ptr` when ownership is already genuinely shared.',
        },
        {
          id: 'd',
          text: 'A `std::shared_ptr<Paragraph>`',
          correct: false,
          explanation:
            'The comment would keep a deleted paragraph alive and could not tell that it was deleted. A `std::shared_ptr` owns; a comment does not own its paragraph.',
        },
      ],
    },
    {
      id: 'q08',
      kind: 'fact',
      select: 'one',
      prompt:
        'A transfer between two warehouses throws part way through. Afterwards nothing has leaked, and both warehouses are valid objects that keep their invariants, but the source has already lost three items that the destination never received. Which guarantee did the transfer give?',
      lesson: {
        pageId: 'ADV-02',
        route: '/advanced/exception-safety/#the-three-guarantees',
        label: 'Exception safety and failure atomicity: the three guarantees',
      },
      options: [
        {
          id: 'a',
          text: 'Basic',
          correct: true,
          explanation:
            'Right. No leaks and every invariant holds, but the state has changed. Basic is the minimum for any function.',
        },
        {
          id: 'b',
          text: 'Strong',
          correct: false,
          explanation:
            'Strong means the observable state is exactly as before the call: all or nothing. Here the source’s stock changed.',
        },
        {
          id: 'c',
          text: 'None',
          correct: false,
          explanation:
            'With no guarantee, objects may be invalid or leaked. Here both warehouses are valid and nothing leaked.',
        },
        {
          id: 'd',
          text: 'Nothrow',
          correct: false,
          explanation: 'Nothrow means the operation never throws. This one did.',
        },
      ],
    },
    {
      id: 'q09',
      kind: 'fact',
      select: 'one',
      prompt:
        'A transfer works on copies of both warehouses and then puts them in place with two `noexcept` swaps. In the version that runs on the copies, the audit record is written to an outside store first, before any stock changes. Does the whole operation give the strong guarantee?',
      lesson: {
        pageId: 'ADV-02',
        route: '/advanced/exception-safety/#the-strong-guarantee-by-copy-and-swap',
        label: 'Exception safety and failure atomicity: the strong guarantee by copy-and-swap',
      },
      options: [
        {
          id: 'a',
          text: 'Yes: if anything throws, only the copies have changed',
          correct: false,
          explanation:
            'The audit record is not one of the copies. Copy-and-swap is strong only if its effects are on the copied objects, plus at most one step that cannot be undone, which must come last.',
        },
        {
          id: 'b',
          text: 'No: a failure after the audit is written leaves a record of a transfer that never happened, and no swap removes it',
          correct: true,
          explanation:
            'Right. The audit must be the last step that can throw. The lesson’s version is strong only because it records the audit last.',
        },
        {
          id: 'c',
          text: 'No, because the swaps can throw',
          correct: false,
          explanation:
            'The class’s `swap` exchanges the pointers inside the members and allocates nothing, so it is `noexcept`. Copy-and-swap depends on that.',
        },
      ],
    },
    {
      id: 'q10',
      kind: 'fact',
      select: 'many',
      prompt:
        'By the lesson’s rule for `noexcept`, which of these functions of its `Warehouse` class should be marked `noexcept`? Choose all that apply.',
      lesson: {
        pageId: 'ADV-02',
        route: '/advanced/exception-safety/#where-noexcept-belongs',
        label: 'Exception safety and failure atomicity: where noexcept belongs',
      },
      options: [
        {
          id: 'a',
          text: '`swap`, which exchanges the pointers inside the members',
          correct: true,
          explanation:
            'Right. Nothing allocates, so it cannot fail. Leaving `noexcept` off a swap that cannot throw stops other code from building strong operations on top of it.',
        },
        {
          id: 'b',
          text: '`count`, which only reads',
          correct: true,
          explanation: 'Right. It reads and cannot fail.',
        },
        {
          id: 'c',
          text: 'The copy constructor',
          correct: false,
          explanation:
            'It allocates, so it can run out of memory. If an exception tries to leave a `noexcept` function, the program ends, turning an error a caller might handle into an immediate end of the program.',
        },
        {
          id: 'd',
          text: '`receive`, which allocates, checks, and calls the audit store',
          correct: false,
          explanation:
            'It can fail in several ways. The honest promise for an operation that needs memory or another system is basic or strong, not nothrow.',
        },
      ],
    },
    {
      id: 'q11',
      kind: 'fact',
      select: 'many',
      prompt:
        '`record()` adds one to two `std::atomic` counters, `requests` and `failures`, each with `fetch_add`. In a test every request fails. Another thread loads `requests`, then `failures`, while records are made. Which statements are true? Choose all that apply.',
      lesson: {
        pageId: 'ADV-05',
        route: '/advanced/thread-safety/#making-each-number-atomic-is-not-enough',
        label: 'Thread safety and synchronization: making each number atomic is not enough',
      },
      options: [
        {
          id: 'a',
          text: 'No update is lost, and there is no data race',
          correct: true,
          explanation:
            'Right. Each `fetch_add` is one indivisible step, and every access is atomic.',
        },
        {
          id: 'b',
          text: 'The reader can see more failures than requests',
          correct: true,
          explanation:
            'Right. It loads the two values at different moments, so it can see a pair that never existed together. In one of the lesson’s runs, 50,605 of a million pairs of reads did.',
        },
        {
          id: 'c',
          text: 'ThreadSanitizer reports the problem',
          correct: false,
          explanation:
            'It reported nothing. This is a race condition without a data race: every access is safe, and the result is still wrong. TSan does not know the class’s invariants.',
        },
        {
          id: 'd',
          text: 'One mutex that guards both counters, in `record()` and in a reader that copies both under the same lock, fixes it',
          correct: true,
          explanation:
            'Right. Values that must agree need one mutex, and the reader takes a copy under the lock rather than a reference that escapes it.',
        },
      ],
    },
    {
      id: 'q12',
      kind: 'fact',
      select: 'one',
      prompt:
        'Every member of `RequestStats` locks its own mutex, so each call is safe. A caller writes: if `stats.snapshot().failures < 100`, then `stats.record(...)`. What is true?',
      lesson: {
        pageId: 'ADV-05',
        route: '/advanced/thread-safety/#a-sequence-of-safe-calls-is-not-safe',
        label: 'Thread safety and synchronization: a sequence of safe calls is not safe',
      },
      options: [
        {
          id: 'a',
          text: 'It is safe, because each call is thread safe',
          correct: false,
          explanation:
            'Each call is one step under the lock; two calls in a row are not. This is “check then act”, a very common race condition in code whose every call is thread safe.',
        },
        {
          id: 'b',
          text: 'Another thread can record between the check and the record, so the limit can be passed; the class should offer one member that checks and records under one lock',
          correct: true,
          explanation:
            'Right. A caller’s own lock helps only if every other caller takes the same lock, which the class cannot enforce. So the operation users need in one step belongs in the class’s interface.',
        },
        {
          id: 'c',
          text: 'It is a data race, which ThreadSanitizer will report',
          correct: false,
          explanation:
            'Every access happens under the mutex, so there is no data race for TSan to find. The bug is in the logic: a race condition.',
        },
      ],
    },
    {
      id: 'q13',
      kind: 'fact',
      select: 'many',
      prompt:
        '`transfer(from, to)` locks the mutex of `from`, then the mutex of `to`. One thread transfers from account 1 to account 2 while another transfers from 2 to 1, and both hang. Which changes make this deadlock impossible? Choose all that apply.',
      lesson: {
        pageId: 'ADV-06',
        route: '/advanced/deadlocks/#the-four-conditions',
        label: 'Deadlocks and lock ordering: the four conditions',
      },
      options: [
        {
          id: 'a',
          text: 'Lock both mutexes together with one `std::scoped_lock`',
          correct: true,
          explanation:
            'Right. Taking every lock at once removes “hold and wait”: no thread holds one lock while it waits for another.',
        },
        {
          id: 'b',
          text: 'Always lock the account with the lower id first',
          correct: true,
          explanation:
            'Right. One fixed order for every thread removes “circular wait”, so no cycle can form.',
        },
        {
          id: 'c',
          text: 'Make each account’s mutex a `std::recursive_mutex`',
          correct: false,
          explanation:
            'A recursive mutex lets the thread that already holds it lock it again. Here two different threads each wait for a lock the other holds, so nothing changes.',
        },
        {
          id: 'd',
          text: 'Add a short sleep between taking the two locks',
          correct: false,
          explanation:
            'A sleep changes only the timing. Each thread can still hold one lock while waiting for the other, so the cycle can still form.',
        },
      ],
    },
    {
      id: 'q14',
      kind: 'fact',
      select: 'one',
      prompt:
        '`transfer` tells a listener about each transfer. The listener shows the new balance by calling `bank.balance(to)`, which locks that account’s mutex. Where should `transfer` call the listener?',
      lesson: {
        pageId: 'ADV-06',
        route: '/advanced/deadlocks/#fix-3-never-call-unknown-code-while-holding-a-lock',
        label: 'Deadlocks and lock ordering: never call unknown code while holding a lock',
      },
      options: [
        {
          id: 'a',
          text: 'Inside the locked block, so the listener sees the accounts while nothing else can change them',
          correct: false,
          explanation:
            'The listener’s call to `balance` would try to lock a `std::mutex` the same thread already holds: undefined behaviour, and a hang in practice. A slow listener would also hold up every transfer on those accounts.',
        },
        {
          id: 'b',
          text: 'Inside the locked block, after changing the account mutexes to `std::recursive_mutex`',
          correct: false,
          explanation:
            'That stops the hang but hides the design problem. The listener could see the accounts before the ledger and balances agree, would still hold up other transfers, and its own locks would still add hidden edges to the lock-order graph.',
        },
        {
          id: 'c',
          text: 'After the locks are released, passing a `Transfer` value built beforehand',
          correct: true,
          explanation:
            'Right. Build the value, do the work under the locks, release them, then call out. The listener also sees the transfer already finished, which is what a notification should report.',
        },
      ],
    },
    {
      id: 'q15',
      kind: 'fact',
      select: 'many',
      prompt: 'Which of these statements about C++ threads are true? Choose all that apply.',
      lesson: {
        pageId: 'ADV-07',
        route: '/advanced/async-cancellation-shutdown/#the-tools-c20-gives-you',
        label: 'Asynchronous work, cancellation, and shutdown: the tools C++20 gives you',
      },
      options: [
        {
          id: 'a',
          text: 'Destroying a `std::thread` that is still joinable calls `std::terminate()`, even if its function has already finished',
          correct: true,
          explanation:
            'Right. Its owner must call `join()` or `detach()` first. A finished thread that nobody joined is still joinable.',
        },
        {
          id: 'b',
          text: 'The destructor of a `std::jthread` asks the thread to stop, then joins it',
          correct: true,
          explanation: 'Right. That is what makes `std::jthread` a thread that joins itself.',
        },
        {
          id: 'c',
          text: 'A stop request ends the thread at once, wherever it is',
          correct: false,
          explanation:
            'Cancellation in C++ is cooperative: one side asks, and the running code checks its `std::stop_token` at points where stopping is safe. A thread killed at an arbitrary instruction could leave a lock held or an object half changed.',
        },
        {
          id: 'd',
          text: 'An exception that escapes a thread’s function is passed on to the thread that joins it',
          correct: false,
          explanation:
            'The program calls `std::terminate()`. To carry an exception to another thread, catch it in the thread, or let a `std::packaged_task` store it in a future, whose `get()` throws it again.',
        },
      ],
    },
    {
      id: 'q16',
      kind: 'fact',
      select: 'one',
      prompt:
        'A thread pool has a `std::mutex`, a job queue, a condition variable, and a `std::vector<std::jthread>` of workers that use all three. Where should the workers member be declared?',
      lesson: {
        pageId: 'ADV-07',
        route: '/advanced/async-cancellation-shutdown/#the-design',
        label: 'Asynchronous work, cancellation, and shutdown: the design',
      },
      options: [
        {
          id: 'a',
          text: 'Last, so that it is destroyed first, while the mutex, the queue, and the condition variable still exist',
          correct: true,
          explanation:
            'Right. Members are destroyed in the reverse of the order they are declared. Normally `shutdown()` has already joined the workers; the order is the safety net for paths where it has not, such as a constructor that throws after starting some workers.',
        },
        {
          id: 'b',
          text: 'First, so that the workers start as early as possible',
          correct: false,
          explanation:
            'When the workers start is set by the constructor body, which runs after every member exists, so declaring them first gains nothing. It does change destruction: declared first, the workers are destroyed last, so on a path where `shutdown()` has not run they would still be running while the mutex, the queue, and the condition variable are destroyed.',
        },
        {
          id: 'c',
          text: 'Anywhere, because the destructor joins the workers',
          correct: false,
          explanation:
            'A destructor does not run when the constructor throws, so a worker started part way through construction is stopped only by the member’s own destructor. The declaration order decides whether the data still exists then.',
        },
      ],
    },
    {
      id: 'q17',
      kind: 'fact',
      select: 'one',
      prompt:
        'A shop retries a card charge after a timeout, sending an idempotency key with each attempt. How should the key be made?',
      lesson: {
        pageId: 'ADV-09',
        route: '/advanced/idempotency-and-retries/#the-idempotency-key-the-callers-half',
        label: 'Idempotency, retries, and duplicate handling: the caller’s half',
      },
      options: [
        {
          id: 'a',
          text: 'Derived from the order, such as from its id, so every retry of that payment sends the same key',
          correct: true,
          explanation:
            'Right. The key names the intent, not the attempt. Deriving it from the order lets the shop rebuild it after a restart.',
        },
        {
          id: 'b',
          text: 'A new random key for each attempt',
          correct: false,
          explanation:
            'Then every attempt looks new to the provider, which is exactly the double charge the key exists to prevent.',
        },
        {
          id: 'c',
          text: 'A random key made at the first attempt and kept only in memory',
          correct: false,
          explanation:
            'A random key works only if it is saved with the order before the first try. Kept only in memory, a shop that crashes and restarts makes a new one.',
        },
      ],
    },
    {
      id: 'q18',
      kind: 'fact',
      select: 'one',
      prompt:
        'The requirement is “both patients are reminded”, in any order. Which test survives a refactoring that sends the earliest appointment first, which keeps every requirement?',
      lesson: {
        pageId: 'TST-02',
        route: '/testing/test-doubles-and-seams/#over-mocking-tests-that-check-how-not-what',
        label: 'Test doubles, seams, and designing for testability: over-mocking',
      },
      options: [
        {
          id: 'a',
          text: 'A spy records each message sent, and the test checks which phones were sent to, in any order',
          correct: true,
          explanation:
            'Right. A spy lets the test decide afterwards what to look at, so it checks what was required and nothing more.',
        },
        {
          id: 'b',
          text: 'A strict, ordered mock expects the two messages in the order they were booked',
          correct: false,
          explanation:
            'When the lesson ran this, the mock test failed against the refactored copy, although every requirement still held. It checked how, not what: an order nobody required.',
        },
        {
          id: 'c',
          text: 'A stub gives canned answers, and the test checks only that no exception was thrown',
          correct: false,
          explanation:
            'A stub remembers nothing, so this test cannot tell whether anyone was reminded at all.',
        },
      ],
    },
    {
      id: 'q19',
      kind: 'fact',
      select: 'many',
      prompt:
        'A copy of a thread-safe queue reads its waiting counts in `stats()` without the lock, while other threads write them under the lock. Built without sanitizers, its thread tests passed 100 times out of 100. Which statements are true? Choose all that apply.',
      lesson: {
        pageId: 'TST-04',
        route: '/testing/concurrency-testing/#threadsanitizer-what-it-finds-and-what-it-misses',
        label: 'Testing concurrent code and its limits: what ThreadSanitizer finds and misses',
      },
      options: [
        {
          id: 'a',
          text: 'It is a data race, so it is undefined behaviour',
          correct: true,
          explanation:
            'Right. Two threads touch the same memory, at least one writes, and nothing orders the accesses.',
        },
        {
          id: 'b',
          text: 'A ThreadSanitizer build of the same tests reported it',
          correct: true,
          explanation: 'Right. Built with Clang and TSan, the same tests reported two data races.',
        },
        {
          id: 'c',
          text: 'One hundred passes show that the code is correct, at least on that machine',
          correct: false,
          explanation:
            'The reads only happened to give sensible numbers. Passing tests sample a few interleavings; they do not prove concurrent code correct.',
        },
        {
          id: 'd',
          text: 'ThreadSanitizer would also catch a wrong decision made while holding the mutex',
          correct: false,
          explanation:
            'TSan finds data races. A wrong decision with every access under the mutex is a race condition in the logic, and TSan was silent on the lesson’s example of one, correctly.',
        },
      ],
    },
    {
      id: 'q20',
      kind: 'fact',
      select: 'one',
      prompt:
        'A test of a service sometimes fails with no change to the code. The service reads the system clock directly. What does the lesson’s design do about it?',
      lesson: {
        pageId: 'TST-01',
        route: '/testing/strategy/#keeping-tests-deterministic',
        label: 'Testing strategy: keeping tests deterministic',
      },
      options: [
        {
          id: 'a',
          text: 'The service reads the time only through a `Clock` port, and the tests use a `ManualClock`',
          correct: true,
          explanation:
            'Right. The lesson calls each cause of flakiness a design decision, not a testing one: the port exists so the tests can control the time.',
        },
        {
          id: 'b',
          text: 'Failing tests are rerun automatically until they pass',
          correct: false,
          explanation:
            'That is how flaky tests become worse than missing ones: people learn to rerun and ignore them, and then they ignore a real failure.',
        },
        {
          id: 'c',
          text: 'The test sleeps until it is well clear of any time boundary',
          correct: false,
          explanation:
            'The test would still depend on the real clock, and would be slower. The cause, the service reading the real clock, is still there; the lesson removes the cause instead.',
        },
      ],
    },
    {
      id: 'q21',
      kind: 'fact',
      select: 'one',
      prompt:
        'A bill is split between people by weights. Nobody can easily state the right parts for every input, but doubling every weight describes the same proportions. Which kind of test checks that doubling the weights gives exactly the same parts?',
      lesson: {
        pageId: 'TST-03',
        route: '/testing/property-and-table-tests/#metamorphic-properties-compare-two-calls',
        label: 'Property-based and table-driven tests: metamorphic properties',
      },
      options: [
        {
          id: 'a',
          text: 'A metamorphic property',
          correct: true,
          explanation:
            'Right. Change the input in a way whose effect you know, and check that the output changes in that way, or not at all. It needs no knowledge of the right parts, though, like any property, it can itself be wrong.',
        },
        {
          id: 'b',
          text: 'A table-driven test',
          correct: false,
          explanation:
            'A table lists cases with their expected results, so someone must know the right parts for each row.',
        },
        {
          id: 'c',
          text: 'A golden master',
          correct: false,
          explanation:
            'A golden master records today’s output to show that nothing changed during a refactoring. It says nothing about how two calls should relate.',
        },
      ],
    },
  ],
};
