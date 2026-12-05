// PRC-02: concept quiz on the C++ foundations (CPP-*) and modeling (MOD-*)
// sections. Every question and explanation restates what the linked lesson
// section says; when a lesson changes, check the matching question here.
import type { Quiz } from '../../lib/quiz.ts';

export const cppAndModelingQuiz: Quiz = {
  id: 'cpp-and-modeling',
  title: 'C++ foundations and modeling',
  questions: [
    {
      id: 'q01',
      kind: 'fact',
      select: 'one',
      prompt:
        'A type holds an ISBN and a title. Any ISBN can go with any title, and there is no rule linking them. Following this site’s convention, which keyword fits?',
      lesson: {
        pageId: 'CPP-01',
        route: '/cpp/classes-and-access/#struct-or-class',
        label: 'Classes, objects, and access control: struct or class?',
      },
      options: [
        {
          id: 'a',
          text: '`struct`, with public data members',
          correct: true,
          explanation:
            'Right. A `struct` is for plain data whose members can each take any value independently. There is no combination of values that must never exist, so there is nothing to protect.',
        },
        {
          id: 'b',
          text: '`class`, with private members and a getter and a setter for each',
          correct: false,
          explanation:
            'A getter and a setter for every field add code and protect nothing, because any value can still be set. A `class` with private data is for a type with an invariant.',
        },
        {
          id: 'c',
          text: '`class`, because a `struct` cannot have member functions or constructors',
          correct: false,
          explanation:
            'The premise is false. In C++ the only difference is the default access: `struct` members and bases are public until said otherwise, `class` members and bases are private. Either can have member functions and constructors.',
        },
      ],
    },
    {
      id: 'q02',
      kind: 'fact',
      select: 'many',
      prompt:
        'Following the convention on this site, which of these only observe an object, without owning it? Choose all that apply.',
      lesson: {
        pageId: 'CPP-05',
        route: '/cpp/references-pointers-ownership/#reading-ownership-from-signatures',
        label: 'References, pointers, and ownership: reading ownership from signatures',
      },
      options: [
        {
          id: 'a',
          text: 'A `const Member&` parameter',
          correct: true,
          explanation:
            'Right. A `const T&` borrows the object for reading during the call. It is never null, and it does not own.',
        },
        {
          id: 'b',
          text: 'A `const Member*` parameter',
          correct: true,
          explanation:
            'Right. A raw pointer observes an object that may be absent (`nullptr`). In well-designed modern C++, raw pointers and references never own.',
        },
        {
          id: 'c',
          text: 'A `std::unique_ptr<Member>` parameter',
          correct: false,
          explanation:
            'A `std::unique_ptr` owns exclusively. Passing one by value transfers ownership to the function.',
        },
        {
          id: 'd',
          text: 'A `std::vector<Member>` data member',
          correct: false,
          explanation:
            'Containers own their elements. The members live inside the vector and are destroyed with it.',
        },
      ],
    },
    {
      id: 'q03',
      kind: 'fact',
      select: 'one',
      prompt:
        'A function takes a `Notice` by value. A caller passes an `OverdueNotice`, which derives from `Notice` and overrides the virtual function `text()`. What does `text()` return inside the function?',
      lesson: {
        pageId: 'CPP-03',
        route: '/cpp/value-and-reference-semantics/#slicing-when-a-copy-loses-part-of-the-object',
        label: 'Value semantics and reference semantics: slicing',
      },
      options: [
        {
          id: 'a',
          text: 'The `Notice` version, because only the `Notice` part was copied',
          correct: true,
          explanation:
            'Right. A `Notice` parameter has room for a `Notice` and nothing more, so the derived part is sliced off. This compiles without a warning and is not undefined behaviour; it is just not what was intended. Pass polymorphic objects by reference or pointer.',
        },
        {
          id: 'b',
          text: 'The `OverdueNotice` version, because `text()` is virtual',
          correct: false,
          explanation:
            'A virtual call runs the version for the object’s real type, but after the copy the real type is `Notice`. The override would run through a `const Notice&`, which refers to the caller’s actual object.',
        },
        {
          id: 'c',
          text: 'Nothing: the call does not compile',
          correct: false,
          explanation:
            'It compiles. That is what makes slicing a trap: the lesson notes that GCC and Clang give no warning with the site’s warning flags.',
        },
      ],
    },
    {
      id: 'q04',
      kind: 'fact',
      select: 'one',
      prompt:
        'A `const` member function `total_copies()` caches the total it computes, so the second call is faster. How does the lesson say to write the cache?',
      lesson: {
        pageId: 'CPP-04',
        route: '/cpp/const-correctness/#logical-constness-and-mutable',
        label: 'const correctness: logical constness and mutable',
      },
      options: [
        {
          id: 'a',
          text: 'Declare the cache `mutable`, clear it in every function that changes the real state, and do not assume the `const` function is safe to call from several threads',
          correct: true,
          explanation:
            'Right. `const` means logical constness: callers cannot observe the cache. `mutable` brings two obligations: every change must invalidate the cache, and two threads calling the `const` function can write the cache at the same time, which is a data race.',
        },
        {
          id: 'b',
          text: 'Use `const_cast` on `this` inside `total_copies()` to write the cache',
          correct: false,
          explanation:
            'Casting `const` away to modify an object breaks the design’s promises, and is undefined behaviour if the object was defined `const`.',
        },
        {
          id: 'c',
          text: 'Remove `const` from `total_copies()`, because it writes a data member',
          correct: false,
          explanation:
            'Callers holding a `const` reference could then no longer ask for the total, although nothing they can observe changes. The interface should express logical constness, not bitwise constness.',
        },
      ],
    },
    {
      id: 'q05',
      kind: 'fact',
      select: 'one',
      prompt:
        'A class acquires a file handle in its constructor and closes it in its destructor. What does this guarantee?',
      lesson: {
        pageId: 'CPP-06',
        route: '/cpp/raii/#raii-the-destructor-does-the-cleanup',
        label: 'RAII and resource management: the destructor does the cleanup',
      },
      options: [
        {
          id: 'a',
          text: 'The file is closed on every path out of the owning object’s scope, including early returns and exceptions',
          correct: true,
          explanation:
            'Right. A local object’s lifetime ends on every path out of its scope, and its destructor runs then. The lesson notes the exception: a program ended abruptly, for example by `std::abort` or by an exception that no `catch` handles, is not guaranteed to unwind.',
        },
        {
          id: 'b',
          text: 'The file is closed when the program exits, but not earlier',
          correct: false,
          explanation:
            'Release happens exactly when the owning object is destroyed, which for a local object is the end of its scope, not the end of the program.',
        },
        {
          id: 'c',
          text: 'Nothing extra: callers must still call a close function on every path',
          correct: false,
          explanation:
            'Manual release on every path is the problem RAII solves. It works until someone adds a path; the destructor removes the need to remember.',
        },
      ],
    },
    {
      id: 'q06',
      kind: 'fact',
      select: 'one',
      prompt:
        'A `Member` owns one `Address`. The address is small, is not polymorphic, is not shared, and nothing else holds a pointer to it. How should `Member` hold it?',
      lesson: {
        pageId: 'CPP-07',
        route: '/cpp/smart-pointers/#values-first',
        label: 'Smart pointers: values first',
      },
      options: [
        {
          id: 'a',
          text: 'As a plain `Address` data member',
          correct: true,
          explanation:
            'Right. Own by value first. A value needs no pointer, no allocation, and no thought about who deletes it.',
        },
        {
          id: 'b',
          text: 'As a `std::unique_ptr<Address>`',
          correct: false,
          explanation:
            'A smart pointer is for an object that is polymorphic, must outlive its scope, must not move, or is truly shared. None of these applies, so the heap object and the possible null add cost and checks for no benefit.',
        },
        {
          id: 'c',
          text: 'As a `std::shared_ptr<Address>`',
          correct: false,
          explanation:
            'Shared ownership needs a reason: several parts of the program with no single obvious owner. Here the member is the only owner.',
        },
        {
          id: 'd',
          text: 'As an `Address*` created with `new` and deleted in the destructor',
          correct: false,
          explanation:
            'Never own with a raw pointer and `new`/`delete`. It also needs hand-written copy and move operations, and every early return or exception becomes a possible leak.',
        },
      ],
    },
    {
      id: 'q07',
      kind: 'fact',
      select: 'one',
      prompt:
        'Code calls `Buffer b = std::move(a);` where `a` was declared `const Buffer a = ...;`. `Buffer` has both a copy constructor and a move constructor. What happens?',
      lesson: {
        pageId: 'CPP-08',
        route: '/cpp/copy-and-move/#stdmove-is-only-a-cast',
        label: 'Copy and move semantics: std::move is only a cast',
      },
      options: [
        {
          id: 'a',
          text: '`a` is copied, silently',
          correct: true,
          explanation:
            'Right. `std::move` is only a cast; here it gives a `const Buffer&&`. The move constructor takes a non-const `Buffer&&` and cannot accept it, but the copy constructor, taking `const Buffer&`, can.',
        },
        {
          id: 'b',
          text: '`a` is moved, and is left empty',
          correct: false,
          explanation:
            'Moving changes the source, so a move constructor cannot take a `const` object. Whether anything moves depends on which constructor is chosen, not on `std::move` itself.',
        },
        {
          id: 'c',
          text: 'The code does not compile',
          correct: false,
          explanation:
            'It compiles, and the lesson notes that GCC and Clang give no warning with the site’s flags. Do not make an object `const` if you intend to move from it.',
        },
      ],
    },
    {
      id: 'q08',
      kind: 'fact',
      select: 'one',
      prompt:
        'A class `Session` has two data members: a `std::string` and a `ConnectionHandle`, an RAII class that already manages one connection correctly. Which of the five special member functions should `Session` declare?',
      lesson: {
        pageId: 'CPP-09',
        route: '/cpp/rule-of-zero-and-five/#the-rule-of-zero',
        label: 'Rule of Zero, Rule of Five: the Rule of Zero',
      },
      options: [
        {
          id: 'a',
          text: 'None of them',
          correct: true,
          explanation:
            'Right. This is the Rule of Zero: a class that is not specifically about managing a resource declares none of the five. The generated ones work member by member, and each member manages itself.',
        },
        {
          id: 'b',
          text: 'All five, because it holds a resource',
          correct: false,
          explanation:
            'The Rule of Five is for a class that manages a resource directly. `Session` holds the connection through `ConnectionHandle`, which already does that job.',
        },
        {
          id: 'c',
          text: 'Only a destructor that closes the connection',
          correct: false,
          explanation:
            '`ConnectionHandle` already closes it, so a second close would be wrong. Declaring a destructor also stops the move operations from being generated.',
        },
      ],
    },
    {
      id: 'q09',
      kind: 'fact',
      select: 'one',
      prompt:
        'A `std::unique_ptr<Record>` holds a `LoanRecord`, which derives from `Record`. `Record` has a public destructor that is not virtual. What happens when the pointer is destroyed?',
      lesson: {
        pageId: 'CPP-10',
        route: '/cpp/inheritance-and-interfaces/#why-the-destructor-must-be-virtual',
        label: 'Inheritance and interfaces: why the destructor must be virtual',
      },
      options: [
        {
          id: 'a',
          text: 'Undefined behaviour: the delete goes through a `Record*`, and the `LoanRecord` part is not properly destroyed',
          correct: true,
          explanation:
            'Right. Without a virtual destructor, deleting through a base pointer runs the destructor that the pointer’s type names. The standard calls this undefined behaviour; in the lesson’s example the `title` string leaks. A class used through base pointers needs a public virtual destructor.',
        },
        {
          id: 'b',
          text: 'Nothing goes wrong, because `std::unique_ptr` always calls the right destructor',
          correct: false,
          explanation:
            'A `std::unique_ptr<Record>` deletes through a `Record*`; it does not remember the derived type. The lesson’s flawed example is exactly this case.',
        },
        {
          id: 'c',
          text: 'The code does not compile until the destructor is made virtual',
          correct: false,
          explanation:
            'It compiles. That is why the lesson says a class not designed as a base should not be derived from, and an interface should declare a public virtual destructor.',
        },
      ],
    },
    {
      id: 'q10',
      kind: 'fact',
      select: 'one',
      prompt:
        'A report base class has subclasses that each fix two things: the format (CSV or HTML) and the selection (overdue loans or all loans). Why does the composition lesson redesign it?',
      lesson: {
        pageId: 'CPP-11',
        route: '/cpp/composition-vs-inheritance/#the-problem-a-hierarchy-built-for-reuse',
        label: 'Composition over inheritance: a hierarchy built for reuse',
      },
      options: [
        {
          id: 'a',
          text: 'Two independent choices are tied together in one hierarchy, so classes multiply with each new option; a report that has a formatter and a filter lets each vary on its own',
          correct: true,
          explanation:
            'Right. Inheriting only to reuse code couples a class to its base’s implementation and makes independent choices multiply into classes. With composition, the parts can be chosen at run time and tested alone.',
        },
        {
          id: 'b',
          text: 'Inheritance is always wrong for reuse in C++, so every base class should be replaced',
          correct: false,
          explanation:
            'The lesson says composition is the default for reuse, not that inheritance is always wrong. Its `Formatter` is still an interface with several implementations, which is inheritance used well.',
        },
        {
          id: 'c',
          text: 'Virtual function calls are too slow for printing reports',
          correct: false,
          explanation:
            'Speed is not the problem the lesson describes, and the redesign still calls the formatter through virtual functions.',
        },
      ],
    },
    {
      id: 'q11',
      kind: 'judgement',
      select: 'one',
      prompt:
        'A small club has about 200 members. It lists them in the order they joined, and looks one up by ID a few times a day. Which container design fits?',
      note: 'Both vector designs can be defended. The deciding fact is how often lookups by ID happen: a second index makes them fast, but every change must then update both containers and keep them in agreement.',
      lesson: {
        pageId: 'CPP-12',
        route: '/cpp/containers-and-complexity/#choosing-a-container',
        label: 'Containers and complexity: choosing a container',
      },
      options: [
        {
          id: 'a',
          text: 'One `std::vector<Member>` in joining order, searched linearly by ID',
          correct: true,
          explanation:
            'Defensible, and the simplest. The lesson says that for a few hundred members searched occasionally, one vector and a linear search may be the better design. Big-O describes growth, not speed for small data.',
        },
        {
          id: 'b',
          text: 'A `std::vector<Member>` in joining order, plus a `std::unordered_map` from ID to position in the vector',
          correct: true,
          explanation:
            'Defensible if lookups become frequent; this is the lesson’s member index. The cost is a second container that every change must update. The map stores positions, not pointers, because adding to the vector can invalidate pointers into it.',
        },
        {
          id: 'c',
          text: 'Only a `std::unordered_map` from ID to `Member`',
          correct: false,
          explanation:
            'An unordered map does not keep joining order, which the club needs for its list.',
        },
        {
          id: 'd',
          text: 'A `std::set` of members sorted by name',
          correct: false,
          explanation:
            'Sorted order by name answers neither question: it loses joining order and does not look up by ID.',
        },
      ],
    },
    {
      id: 'q12',
      kind: 'fact',
      select: 'one',
      prompt:
        'A checkout applies a pricing rule that the shop manager chooses from a settings screen while the program runs. Which form of polymorphism does the lesson recommend?',
      lesson: {
        pageId: 'CPP-13',
        route: '/cpp/templates-and-polymorphism/#when-to-use-which',
        label: 'Templates and polymorphism: when to use which',
      },
      options: [
        {
          id: 'a',
          text: 'An interface with virtual functions',
          correct: true,
          explanation:
            'Right. Virtual functions fit when the implementation is chosen or changed at run time, such as from configuration or a user’s choice.',
        },
        {
          id: 'b',
          text: 'A class template with the rule as a type parameter',
          correct: false,
          explanation:
            'A template chooses the implementation when compiling. `Checkout<A>` and `Checkout<B>` are unrelated types, so the rule cannot be swapped while the program runs.',
        },
        {
          id: 'c',
          text: 'A template, because virtual calls are always too slow',
          correct: false,
          explanation:
            'The call-cost difference is real but usually small; it matters for operations called millions of times in a loop. Measure before choosing a template for speed alone.',
        },
      ],
    },
    {
      id: 'q13',
      kind: 'fact',
      select: 'one',
      prompt:
        'A self-service kiosk parses a member ID typed by a member. Bad input is common, and the kiosk must tell the member why the ID was refused. How should the parser report failure?',
      lesson: {
        pageId: 'CPP-14',
        route: '/cpp/errors-and-contracts/#choosing-a-style',
        label: 'Errors, exceptions, and contracts: choosing a style',
      },
      options: [
        {
          id: 'a',
          text: 'Return a `std::variant` holding either the ID or a reason for the failure',
          correct: true,
          explanation:
            'Right. Bad input is an expected failure that the caller handles on the spot, so an error value fits, and the variant carries the reason the kiosk must show.',
        },
        {
          id: 'b',
          text: 'Return a `std::optional` holding the ID',
          correct: false,
          explanation:
            '`std::optional` fits when the caller only needs to know whether it worked. Here the kiosk needs the reason, which an empty optional does not carry.',
        },
        {
          id: 'c',
          text: 'Throw an exception',
          correct: false,
          explanation:
            'Exceptions fit failures that are rare and that only code far up the call stack can handle. A typo at a kiosk is neither.',
        },
      ],
    },
    {
      id: 'q14',
      kind: 'fact',
      select: 'many',
      prompt:
        'A late fee is 25 cents a day, capped at 1000 cents, so the cap is reached at exactly 40 days late. Which numbers of days late are boundary values worth a test? Choose all that apply.',
      lesson: {
        pageId: 'CPP-16',
        route: '/cpp/testing-basics/#boundary-values',
        label: 'Testing basics: boundary values',
      },
      options: [
        {
          id: 'a',
          text: '0 (returned on the due date)',
          correct: true,
          explanation: 'Right. 0 is the edge between on time and late; the fee must be 0.',
        },
        {
          id: 'b',
          text: '1 (the first late day)',
          correct: true,
          explanation: 'Right. The first day that costs money is just past the on-time edge.',
        },
        {
          id: 'c',
          text: '20',
          correct: false,
          explanation:
            'An ordinary value in the middle of the range. It is a fine example, but bugs rarely hide in the middle; they hide at the edges.',
        },
        {
          id: 'd',
          text: '40 (the cap reached exactly)',
          correct: true,
          explanation:
            'Right. A `<` written instead of `<=` would show here. The lesson tests 39, 40, and 41: each limit, and the values just inside and outside it.',
        },
        {
          id: 'e',
          text: '41 (past the cap)',
          correct: true,
          explanation: 'Right. Just outside the limit: the fee must stay at the cap.',
        },
      ],
    },
    {
      id: 'q15',
      kind: 'fact',
      select: 'one',
      prompt:
        'In the lending example, the rule "may this member borrow another copy?" depends on the member’s limit and whether the account is blocked, given how many loans they have now. Which object should answer it?',
      lesson: {
        pageId: 'MOD-01',
        route: '/modeling/responsibilities/#give-each-responsibility-to-the-object-that-knows',
        label: 'Objects, classes, and responsibilities: the object that knows',
      },
      options: [
        {
          id: 'a',
          text: 'The member account',
          correct: true,
          explanation:
            'Right. Give a responsibility to the object that has the information it needs (information expert). The limit and the blocked flag are facts about the member, and the loan ledger supplies the count.',
        },
        {
          id: 'b',
          text: 'The loan desk, the coordinator that handles the request',
          correct: false,
          explanation:
            'The coordinator asks the others in the right order and decides the result, but it holds no rules of its own: it decides the order, not the rules.',
        },
        {
          id: 'c',
          text: 'The catalog',
          correct: false,
          explanation:
            'The catalog knows the library’s copies, not the member’s limit or whether the account is blocked.',
        },
      ],
    },
    {
      id: 'q16',
      kind: 'fact',
      select: 'many',
      prompt:
        'Which of these are value objects, defined only by their values? Ask: if two have exactly the same attributes, are they the same thing? Choose all that apply.',
      lesson: {
        pageId: 'MOD-02',
        route: '/modeling/entities-values-services/#three-kinds-of-domain-concept',
        label: 'Entities, value objects, and domain services: three kinds of domain concept',
      },
      options: [
        {
          id: 'a',
          text: 'An amount of money, such as $10',
          correct: true,
          explanation:
            'Right. $10 is $10; there is no “which $10”. If any part changes, it is a different value.',
        },
        {
          id: 'b',
          text: 'A library member',
          correct: false,
          explanation:
            'Two members both named “Sam Lee” at the same address are two people. A member has an identity that lasts while their name, address, and balance change, so it is an entity.',
        },
        {
          id: 'c',
          text: 'An e-mail address that is checked when it is created',
          correct: true,
          explanation:
            'Right. The lesson’s `EmailAddress` is a value object with a rule: it can only be created by `parse`, which checks the text, so every one in the program is already valid. Two equal addresses are interchangeable.',
        },
        {
          id: 'd',
          text: '“Charge the late fee for a return”',
          correct: false,
          explanation:
            'This is an operation that belongs to no single entity or value: a domain service.',
        },
      ],
    },
    {
      id: 'q17',
      kind: 'fact',
      select: 'one',
      prompt:
        'Why give member IDs and copy IDs their own small types, each with an `explicit` constructor, instead of using `int` for both?',
      lesson: {
        pageId: 'MOD-03',
        route: '/modeling/identity-and-equality/#strong-id-types',
        label: 'Identity and equality: strong ID types',
      },
      options: [
        {
          id: 'a',
          text: 'So that passing a copy ID where a member ID is expected, or the arguments the wrong way round, does not compile',
          correct: true,
          explanation:
            'Right. `MemberId` and `CopyId` are unrelated types, and the `explicit` constructor means an `int` never silently becomes one. The cost is a few lines per ID type.',
        },
        {
          id: 'b',
          text: 'So that the IDs use less memory than an `int`',
          correct: false,
          explanation: 'The wrapper holds the same number. The benefit is type checking, not size.',
        },
        {
          id: 'c',
          text: 'Because an `int` cannot be used as a key in `std::map`',
          correct: false,
          explanation:
            'An `int` can be a map key. A strong ID type needs ordering (the defaulted `operator<=>`) to be one too; that is a requirement, not the reason for the type.',
        },
      ],
    },
    {
      id: 'q18',
      kind: 'judgement',
      select: 'one',
      prompt:
        'A course refers to its lead instructor. The instructor exists independently and teaches other courses too; the course does not own them. How should `Course` hold the instructor?',
      note: 'The first two options are both associations, and both are defended in the lesson. An ID is the better choice when lifetimes are long or unclear; a pointer is fine when every object’s lifetime is obvious, as in the lesson’s example.',
      lesson: {
        pageId: 'MOD-04',
        route: '/modeling/relationships/#other-designs',
        label: 'Relationships: other designs',
      },
      options: [
        {
          id: 'a',
          text: 'An `InstructorId`, looked up in a directory when needed',
          correct: true,
          explanation:
            'Defensible. Nothing can dangle: if the instructor leaves, the lookup fails and the code must handle it. The cost is a lookup, and a directory that every user of the course must reach.',
        },
        {
          id: 'b',
          text: 'A `const Instructor*` member, with a comment that the instructor must outlive the course',
          correct: true,
          explanation:
            'Defensible, and what the lesson’s example does, because every object lives in `main` and the lifetimes are obvious. Write the lifetime rule next to every non-owning pointer member.',
        },
        {
          id: 'c',
          text: 'A `std::shared_ptr<Instructor>`',
          correct: false,
          explanation:
            'That changes the meaning: the course now shares ownership, and an instructor who leaves stays in memory while a course still points at them. Shared ownership is rarely right for “knows about”.',
        },
        {
          id: 'd',
          text: 'An `Instructor` value member',
          correct: false,
          explanation:
            'A value member is composition: the course would hold its own copy, which dies with it, and changes to the real instructor would not be seen.',
        },
      ],
    },
    {
      id: 'q19',
      kind: 'fact',
      select: 'one',
      prompt:
        'An order may have one delivery note, or none (multiplicity `0..1`). The order owns the note. Which C++ type says this in the type itself?',
      lesson: {
        pageId: 'MOD-05',
        route: '/modeling/multiplicity-and-lifecycle/#from-multiplicity-to-c-type',
        label: 'Multiplicity and object lifecycle: from multiplicity to C++ type',
      },
      options: [
        {
          id: 'a',
          text: '`std::optional<DeliveryNote>`',
          correct: true,
          explanation:
            'Right. For an owned `0..1`, `std::optional` says in the type that the value may be absent, so every reader must check.',
        },
        {
          id: 'b',
          text: 'A plain `std::string` member, empty when there is no note',
          correct: false,
          explanation:
            'A plain member fits `1`. Using a special “no value”, such as an empty string, for `0..1` hides the check that readers must make.',
        },
        {
          id: 'c',
          text: '`std::vector<DeliveryNote>`',
          correct: false,
          explanation:
            'A container fits `0..*`. It would allow two notes, which the multiplicity forbids, and nothing in the type says so.',
        },
      ],
    },
    {
      id: 'q20',
      kind: 'fact',
      select: 'one',
      prompt:
        'A bank account’s `withdraw` must keep the account’s invariants true even when it refuses. In which order does the lesson’s `withdraw` work?',
      lesson: {
        pageId: 'MOD-06',
        route: '/modeling/invariants/#the-example-a-basic-bank-account',
        label: 'Invariants and class contracts: a basic bank account',
      },
      options: [
        {
          id: 'a',
          text: 'Reject caller mistakes, then check the business rules, then make the change',
          correct: true,
          explanation:
            'Right. A bad argument throws before anything changes, and a refusal returns an outcome and changes nothing, so the invariants are still true. The change comes only after every check.',
        },
        {
          id: 'b',
          text: 'Make the change, then check the rules, and undo the change if a rule is broken',
          correct: false,
          explanation:
            'Between the change and the undo, the invariants are false, and if the undo fails or an exception is thrown, they stay false. Check before changing.',
        },
        {
          id: 'c',
          text: 'Check the business rules first, then the arguments, then make the change',
          correct: false,
          explanation:
            'The lesson checks arguments first, so a negative amount throws `std::invalid_argument` even on a closed account, instead of being reported as a normal refusal.',
        },
      ],
    },
    {
      id: 'q21',
      kind: 'fact',
      select: 'one',
      prompt:
        'A loan’s event functions each `switch` over its `enum class` state. Why does the lesson leave out a `default:` label?',
      lesson: {
        pageId: 'MOD-10',
        route: '/modeling/state-diagrams/#from-diagram-to-code',
        label: 'State diagrams and state machines: from diagram to code',
      },
      options: [
        {
          id: 'a',
          text: 'So that GCC and Clang warn about each `switch` that does not handle a newly added state',
          correct: true,
          explanation:
            'Right. With every state listed, `-Wswitch` (part of `-Wall`) reports a missing case. A `default:` would silence that, and the new state would quietly be treated like the others in the `default`.',
        },
        {
          id: 'b',
          text: 'Because a `switch` over an `enum class` cannot have a `default:` label',
          correct: false,
          explanation:
            'It can. The lesson leaves it out on purpose, and adds a `return` after the `switch` because a bad `static_cast` could produce a value outside the enumerators.',
        },
        {
          id: 'c',
          text: 'To make the `switch` run faster',
          correct: false,
          explanation:
            'Speed is not the reason the lesson gives; the reason is the compiler warning.',
        },
      ],
    },
    {
      id: 'q22',
      kind: 'fact',
      select: 'one',
      prompt:
        'A `Member` constructor keeps the member’s name in a data member. How should it take the name?',
      lesson: {
        pageId: 'MOD-12',
        route: '/modeling/member-functions/#parameters-how-to-pass-each-one',
        label: 'Designing member functions: parameters',
      },
      options: [
        {
          id: 'a',
          text: 'As a `std::string` by value, then `std::move` it into a `std::string` member',
          correct: true,
          explanation:
            'Right. This is a sink parameter. A caller with a temporary pays one move, a caller with a named string pays one copy it would pay anyway (plus a cheap move into the member), and a caller who no longer needs its string can move it in.',
        },
        {
          id: 'b',
          text: 'As a `std::string_view`, stored in a `std::string_view` member',
          correct: false,
          explanation:
            '`std::string_view` is for text the function reads without keeping. Never store a view: it would refer to the caller’s characters, which may be gone later.',
        },
        {
          id: 'c',
          text: 'As a `const std::string&`, copied into the member',
          correct: false,
          explanation:
            'This always copies inside the function, even when the caller passes a temporary that could have been moved.',
        },
      ],
    },
  ],
};
