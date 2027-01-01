#pragma once

namespace team16 {

class TicketPavilion {
public:
    TicketPavilion(float x, float z);
    void draw() const;

private:
    float x_;
    float z_;
};

} // namespace team16
