"""
ASGI config for gamelibrary_manager project.

It exposes the ASGI callable as a module-level variable named ``application``.

For more information on this file, see
https://docs.djangoproject.com/en/5.1/howto/deployment/asgi/

Running Django in Uvicorn:
uvicorn [--reload] gamelibrary_manager.asgi:application
"""

import os

from channels.routing import ProtocolTypeRouter
from django.core.asgi import get_asgi_application

os.environ.setdefault('DJANGO_SETTINGS_MODULE', 'gamelibrary_manager.settings')
django_asgi_app = get_asgi_application()

async def lifespan_handler(scope, receive, send):
    if scope["type"] == "lifespan":
        while True:
            message = await receive()
            if message["type"] == "lifespan.startup":
                # Perform startup tasks
                print("Starting up...")
                await send({"type": "lifespan.startup.complete"})

            elif message["type"] == "lifespan.shutdown":
                # Perform shutdown tasks
                print("Shutting down...")
                # Close all database connections
                await send({"type": "lifespan.shutdown.complete"})
                break

application = ProtocolTypeRouter({
    "http": django_asgi_app,
    "lifespan": lifespan_handler
})