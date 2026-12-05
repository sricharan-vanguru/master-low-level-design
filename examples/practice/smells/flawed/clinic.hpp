#pragma once

// FLAWED EXAMPLE (PRC-06, snippet 7): an exercise. Declarations only, compiled
// to show that they build without warnings; never run as a test. The problem
// is named on the page, in the hidden answer. Reworked in
// practice/smells/clinic-split/clinic.hpp.

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace prc_smell_flawed {

// [snippet:flawed]
// FLAWED (exercise: find the problem; do not copy).
struct Patient {
    std::string name;
    std::string phone;
};

struct Appointment {
    int patient_id = 0;
    int doctor_id = 0;
    int start_minute = 0;  // minutes since midnight on the day
    int day = 0;           // days since the clinic opened
};

// Everything the clinic's front desk does.
class ClinicSystem {
public:
    int register_patient(Patient patient);  // returns the new patient's id
    void update_phone(int patient_id, std::string phone);
    int book(int patient_id, int doctor_id, int day, int start_minute);
    void cancel(int appointment_id);
    [[nodiscard]] std::int64_t amount_owed_cents(int patient_id) const;
    void record_payment(int patient_id, std::int64_t cents);
    void send_reminders(int day);  // a text message to each patient seen that day
    [[nodiscard]] std::string monthly_report(int month) const;
    // ... and thirty more

private:
    std::map<int, Patient> patients_;          // by patient id
    std::map<int, Appointment> appointments_;  // by appointment id
    std::map<int, std::int64_t> owed_cents_;   // by patient id
    std::vector<std::string> sent_messages_;
    int next_patient_id_ = 1;
    int next_appointment_id_ = 1;
    std::int64_t fee_per_visit_cents_ = 4'500;
    int reminder_hours_before_ = 24;
};
// [/snippet:flawed]

}  // namespace prc_smell_flawed
