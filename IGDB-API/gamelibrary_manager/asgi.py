"""
ASGI config for gamelibrary_manager project.

It exposes the ASGI callable as a module-level variable named ``application``.

For more information on this file, see
https://docs.djangoproject.com/en/5.1/howto/deployment/asgi/

Running Django in Uvicorn:
uvicorn [--reload] gamelibrary_manager.asgi:application
"""

import os
import django
import asyncio
from django.core.asgi import ASGIHandler
from gamelibrary_manager.settings import auth_API

os.environ.setdefault('DJANGO_SETTINGS_MODULE', 'gamelibrary_manager.settings')

class MyASGIHandler(ASGIHandler):
    def __init__(self):
        super().__init__()
        self.on_shutdown = []

    async def __call__(self, scope, receive, send):
        global IGDBsession
        
        if scope['type'] == 'lifespan':
            while True:
                message = await receive()
                if message['type'] == 'lifespan.startup':
                    # Open API client session
                    IGDBsession = await auth_API()
                    print("API session:", "Closed" if IGDBsession.closed else "Open")
                    self.on_shutdown.append(
                        # Close API session
                        IGDBsession.close
                    )

                    print("Starting up...")
                    await send({'type': 'lifespan.startup.complete'})
                elif message['type'] == 'lifespan.shutdown':
                    # Do some shutdown here!
                    await self.shutdown()
                    print("API session:", "Closed" if IGDBsession.closed else "Open")

                    print("Shutting down...")
                    await send({'type': 'lifespan.shutdown.complete'})
                    return
        await super().__call__(scope, receive, send)

    async def shutdown(self):
        for handler in self.on_shutdown:
            if asyncio.iscoroutinefunction(handler):
                await handler()
            else:
                handler()

def my_get_asgi_application():
    django.setup(set_prefix=False)
    return MyASGIHandler()


application = my_get_asgi_application()