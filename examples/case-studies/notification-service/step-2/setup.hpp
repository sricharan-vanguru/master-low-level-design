#pragma once

// The kinds of notification the shop sends, shared by the demo and the
// tests. In a service this would be read from configuration at start-up.

#include "catalog.hpp"

namespace notify {

// [snippet:kinds]
// Builds the shop's catalog and returns it by value (the Catalog is
// moved out, or built in place, not copied). `inline` lets this
// function be defined in a header that several files include.
//
// Each add takes a Kind written as nested braces, in the order of Kind's
// members: {name, required, channels}. channels is a map, so it is a
// list of {channel, {subject, body}} pairs. Each Template is checked as
// it is made, and add checks the kind, so a typo here throws
// std::invalid_argument when the program starts, not when a message is
// sent.
inline Catalog shop_catalog() {
    Catalog catalog;
    catalog.add({"order-shipped",
                 false,  // not required: the user may turn a channel off
                 {{Channel::email,
                   {Template("Your order {order} has shipped"),
                    Template("Hi {name}, order {order} is on its way. Track it at {tracking}.")}},
                  {Channel::push, {Template("Order shipped"), Template("{order} is on its way")}}}});
    catalog.add({"payment-failed",
                 false,
                 {{Channel::email,
                   {Template("We could not take payment for {order}"),
                    Template("Hi {name}, your card was declined for order {order}. Update it to keep the order.")}},
                  // An SMS has no subject, so its subject is an empty Template.
                  {Channel::sms, {Template(""), Template("Payment for {order} failed. Update your card in the app.")}},
                  {Channel::push, {Template("Payment failed"), Template("Update your card for {order}")}}}});
    catalog.add({"password-reset",
                 true,  // required: the user asked for it, and a reset cannot wait
                 {{Channel::email,
                   {Template("Your reset code"), Template("Your code is {code}. It expires in 10 minutes.")}},
                  {Channel::sms, {Template(""), Template("Reset code {code}, valid for 10 minutes.")}}}});
    return catalog;
}
// [/snippet:kinds]

}  // namespace notify
