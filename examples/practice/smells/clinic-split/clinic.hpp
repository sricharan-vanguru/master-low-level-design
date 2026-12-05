#pragma once

// PRC-06, snippet 7 reworked, as a sketch: declarations only, compiled but
// not run. The front-desk class is split along the data each group of
// functions used, and one short function runs a booking across the parts.
// Ownership: each part owns its own data by value; book_visit borrows the
// parts it is given and keeps no reference. Thread safety: none.

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace prc_smell_fixed {

// [snippet:fixed]
// Small id types, so a patient id cannot be passed where a doctor id goes.
struct PatientId { int value = 0; };
struct DoctorId { int value = 0; };
struct AppointmentId { int value = 0; };
struct Slot { int day = 0; int start_minute = 0; };

struct Patient {
    std::string name;
    std::string phone;
};

// Who the patients are. Used by: registration, phone changes, reminders.
class PatientRegistry {
public:
    PatientId add(Patient patient);
    void update_phone(PatientId patient, std::string phone);
    [[nodiscard]] const Patient& find(PatientId patient) const;  // throws if unknown
private:
    std::map<int, Patient> patients_;  // by PatientId value
    int next_id_ = 1;
};

// Who sees whom, and when. Refuses a slot the doctor already has.
class Diary {
public:
    struct Entry { PatientId patient; DoctorId doctor; Slot slot; };
    AppointmentId book(PatientId patient, DoctorId doctor, Slot slot);
    void cancel(AppointmentId appointment);
    [[nodiscard]] std::vector<Entry> on_day(int day) const;
private:
    std::map<int, Entry> entries_;  // by AppointmentId value
    int next_id_ = 1;
};

// What each patient owes.
class Billing {
public:
    explicit Billing(std::int64_t fee_per_visit_cents);
    void charge_visit(PatientId patient);
    void record_payment(PatientId patient, std::int64_t cents);
    [[nodiscard]] std::int64_t owed_cents(PatientId patient) const;
private:
    std::map<int, std::int64_t> owed_cents_;  // by PatientId value
    std::int64_t fee_per_visit_cents_;
};

// Sends text messages. Owns no patient data: it is told whom to message.
class Reminders {
public:
    void send(const Patient& patient, Slot slot);
    [[nodiscard]] const std::vector<std::string>& sent() const { return sent_; }
private:
    std::vector<std::string> sent_;
};

// The one place that knows a booking touches the diary and the bill.
AppointmentId book_visit(Diary& diary, Billing& billing, PatientId patient,
                         DoctorId doctor, Slot slot);
// [/snippet:fixed]

}  // namespace prc_smell_fixed
