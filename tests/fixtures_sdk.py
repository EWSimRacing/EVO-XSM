"""Synthetic season and classification matching examples/instant-race.txt."""
import json

CARS = [(1, 0, "Example", "Player"), (2, 8, "Ana", "García")]


def season(depth=1):
    scene = {"track_content_data": {"name": "Monza"}, "track_layout_name": "GP"}
    drivers, cars, numbers, seats = [], [], [], []
    for i, number, first, last in CARS:
        reg = str(i)
        key = f"{i:016x}{i:016x}"
        drivers.append(dict(driver_key=key, first_name=first, last_name=last, ai={"strength": 0.91}))
        body = {"pguid": {"a": str(int(reg * 16, 16)), "b": reg}}
        cars.append(dict(registration_key=reg, car_final_states=[{"body": body}]))
        numbers.append(dict(registration_key=reg, assigned_car_number=number))
        seats.append(dict(registration_key=reg, usable_driver_keys=[key]))
    extra = 0
    for _ in range(depth - 1):
        extra = [extra]
    return json.dumps({
        "season_cache": {"current_event_id": 1, "current_session_id": 2},
        "event_map": {"1": {"session_map": {"2": {"scene": scene}}}},
        "entrylist": {"drivers": drivers, "cars": cars},
        "event_mutable_data": {"1": {"cars": numbers, "session_mutable_data": {"2": {"cars": seats}}}},
        "extra": extra,
    }).encode()


def varint(n):
    return bytes([n]) if n < 128 else bytes([128 | (n & 127)]) + varint(n >> 7)


def field(key, value):
    if isinstance(value, int):
        return varint(key << 3) + varint(value)
    if isinstance(value, str):
        value = value.encode()
    return varint((key << 3) | 2) + varint(len(value)) + value


def results():
    data = field(3, "Race") + field(4, "Monza GP") + field(5, "Race")
    for i, number, first, last in CARS:
        row = {1: field(1, i) + field(2, i), 10: 2-i, 11: first, 12: last,
               13: "Test", 15: "Brand", 16: "Model", 17: number, 100: 1,
               103: "02:01.000" if i == 1 else "02:00.000"}
        data += field(10, b"".join(field(k, v) for k, v in row.items()))
    return data
