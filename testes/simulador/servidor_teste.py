import asyncio,logging
from amqtt.broker import Broker
logging.basicConfig(level=logging.ERROR)
async def m():
    b=Broker({'listeners':{'default':{'type':'tcp','bind':'127.0.0.1:18831'}},'plugins':{'amqtt.plugins.authentication.AnonymousAuthPlugin':{'allow_anonymous':True}}})
    await b.start(); await asyncio.sleep(400)
asyncio.run(m())
