# Running example: course enrollment (P-002, Phase 6)

Fixed facts set in P6-B1 (ARC-01, ARC-02). Later Architecture pages and
examples (`architecture/enrollment/*`) must agree with these, or change
them on the page as an explicit new requirement.

## Request

"Students enroll in courses with limited seats. When a course is full
they should be able to wait for a seat, and we should tell them when
they get one." (registrar's office)

## Requirements (as used by the examples)

- E1 A course has a code (`CS101`), a title, and a capacity of at
  least 1 seat.
- E2 A student has an id (`S1`) and a name, and is registered before
  enrolling.
- E3 Enrolling takes a free seat if there is one; otherwise the student
  joins the end of the course's waitlist.
- E4 A student cannot hold a seat and a waitlist place, or two of
  either, in the same course; the request is refused with a reason.
- E5 When a seated student drops, the first student on the waitlist
  takes the seat. A waitlisted student who drops just leaves the list.
- E6 Students are notified when they get a seat (at once or from the
  waitlist) and when they join a waitlist (with their position).
  Delivery is email in the real office; the examples write the
  messages to a stream.
- E7 A course report shows code, title, seats taken and capacity, the
  seated students in enrollment order, and the waitlist in order.
- E8 Unknown students and courses, and malformed commands, are refused
  with a reason; nothing changes.

## Scale and context (assumptions)

- About 2,000 students, 150 courses, up to 300 seats per course; one
  registrar's office; one team maintains the program.
- Seats and the waitlist of a course must always change together
  (consistency), which is easiest inside one process and one store.

## Interface used by the examples

A registrar's console reads one command per line:

```text
course CS101 2 Software Design
student S1 Ada Lovelace
enroll S1 CS101
drop S1 CS101
report CS101
```

Replies start with `ok:` or `refused:`. Every example that implements
this interface runs the same script and must produce the same output,
so the designs can be compared by structure alone.

## Planned changes (used by later pages, not yet implemented)

- Seats and waitlists survive a restart (Repository, transactions).
- A web form replaces the console (API contracts, validation).
- Notifications are sent by email and SMS without slowing enrollment
  (event-driven components).
- Several departments add their own enrollment rules (modules, plug-ins).
