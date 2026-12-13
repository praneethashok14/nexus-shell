import asyncio, sys
from dbus_next.aio import MessageBus
async def main():
    bus = await MessageBus().connect(); await bus.request_name(sys.argv[1]); print("holding", sys.argv[1], flush=True)
    await asyncio.get_event_loop().create_future()
asyncio.run(main())
