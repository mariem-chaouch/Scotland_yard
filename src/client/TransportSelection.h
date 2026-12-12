#ifndef CLIENT__TRANSPORT_SELECTION__H
#define CLIENT__TRANSPORT_SELECTION__H

#include <array>
#include <optional>

#include "state/Ticket.h"

namespace render {

// Sector order follows the transport wheel graphics drawn by BoardLayer.
inline std::optional<state::Ticket> ticketForWheelSector(int sector, bool isMrX)
{
    static constexpr std::array<state::Ticket, 4> mrXSectors = {
        state::TaxiTicket, state::BlackTicket, state::TrainTicket, state::BusTicket
    };
    static constexpr std::array<state::Ticket, 3> detectiveSectors = {
        state::TaxiTicket, state::TrainTicket, state::BusTicket
    };

    if (isMrX) {
        if (sector < 0 || sector >= static_cast<int>(mrXSectors.size()))
            return std::nullopt;
        return mrXSectors[sector];
    }

    if (sector < 0 || sector >= static_cast<int>(detectiveSectors.size()))
        return std::nullopt;
    return detectiveSectors[sector];
}

} // namespace render

#endif
