# Running example: office print-release service (P-002, Phase 4)

Fixed facts set in P4-B1 (REQ-01 – REQ-03). Later Requirements pages and
examples (`requirements/acceptance/print-release`, `requirements/failures/
printer-offline`, `requirements/variants/print-release-a|b`) must agree
with these, or change them on the page as an explicit "new answer".

## Request (step 1, verbatim)

"Printouts pile up at the printers and nobody collects them. Confidential
pages get left lying around. We want print jobs to wait until the person is
standing at the printer. And we need some control over how much people
print." (facilities manager)

## Question log (REQ-02)

- Q1 ~400 staff send jobs via the existing print server (confirmed, IT).
- Q2 no visitors/contractors (confirmed). Q3 facilities sets limits; IT runs it.
- Q4 release at any printer in the building (confirmed).
- Q5 staff badge; badge system maps badge → user (confirmed, IT + security officer).
- Q6 printing only, no copy/scan.
- Q7 500 pages per person per calendar month (confirmed).
- Q8 colour vs black-and-white weighting: OPEN (finance).
- Q9 job that does not fit is not printed; panel says why; facilities can
  grant extra pages (confirmed).
- Q10 unreleased jobs deleted after 24 hours (confirmed, security officer).
- Q11 priority/"urgent printing": OPEN (requested by a department head).
- Q12 ~1,000 jobs/day, peak 9:00–11:00: ASSUMPTION (IT estimate).
- Q13 12 printers on 3 floors. Q14 printing starts within 10 s of badging
  (NFR-1).
- Q15 jam/offline mid-job: unprinted part not lost; can be released again
  at another printer (confirmed).
- Q16 can printers report pages printed?: OPEN (IT / printer supplier).
- Q17 badge system down: no releases until back; no PIN fallback (security).
- REQ-02 change scenario ("managers get priority printing") is hypothetical; its questions are not numbered.
- Q18 (REQ-04) 10 s every time or nearly? → 95% within 10 s (facilities, confirmed); none over 30 s (proposed, assumption).
- Q19 (REQ-04) must held jobs survive a service restart? → ASSUMPTION yes.
- Q20 (REQ-06) does a job refused for quota stay held? → ASSUMPTION yes, until it expires.
- Q21 (REQ-06) do extra pages carry into next month? → ASSUMPTION no.
- Q22 (REQ-06) if one job does not fit, do later jobs still print? → yes, each job judged on its own (facilities, confirmed).
- REQ-08 invariants I-1..I-6 and failures F-1..F-8 (example requirements/failures/printer-offline; jam keeps pages n+1.. held, refunds them; later jobs in that release not attempted; remainder expires from first submission).
- REQ-09 decisions: Q7 conflict (team budget) → per-person quotas for launch, report writer raised to 2,000 via FR-6, team budget (option B) to be costed (facilities). Q19/A4 → CONFIRMED: jobs and balances survive restart, document names not written to disk (facilities + security officer). MoSCoW: Must FR-1,2,3,7,8, NFR-1,3; Should FR-4,5,9, NFR-4; Could FR-6, NFR-5; Won't X4, X8, release records.
- REQ-06 use cases: UC-1 hold, UC-2 release (flows 2a, 3a, 4a, 5a, *a), UC-3 expire, UC-4 grant extra pages, UC-5 set quota (not implemented; gap for REQ-10). Criteria AC-1.1–AC-4.2 = test names.

## Goals, scope (REQ-03)

- G1 fewer uncollected printouts; G2 confidential pages never unattended;
  G3 control printing cost.
- In: S1 hold jobs; S2 release at any printer by badge; S3 24 h expiry;
  S4 monthly per-person quota, refusal, extra pages; S5 jam/offline
  handling; S6 simple admin for quotas.
- Out: X1 visitors (later); X2 copy/scan (never); X3 billing departments
  (later); X4 phone/web release (later); X5 drivers/sending pages (never,
  print server); X6 badge management (never); X7 other buildings (later);
  X8 priority printing (undecided).
- Boundary: print server (jobs in, "print this job" out), printers (badge
  ID + printer ID in, status printed/jammed/offline in), badge system
  (lookup), facilities (quotas). Interfaces named `BadgeDirectory`,
  `PrintServer` (provisional).

## Provisional design names (REQ-01)

`HeldJobs` (each user's waiting jobs, owns jobs by value), `QuotaAccount`
(`try_charge(int pages)` returns false and changes nothing if it does not
fit), `ReleaseStation` (coordinates one release; `release(badge_id)`
returns a result per job). Job state is an `enum class`. Rejected:
charging quota at submission. Change scenarios used: release records
(security officer, REQ-01), delegate release for a colleague (REQ-01
step 12), phone release (REQ-03, undoes X4). Contradiction seed for
REQ-09: facilities "500 pages per person" vs a department head "our team
shares one budget".
