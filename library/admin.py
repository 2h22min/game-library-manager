from django.contrib import admin
from .models import Game, Distributor, GameLog


@admin.register(Game)
class GameAdmin(admin.ModelAdmin):
    list_display = ('name', 'url_igdb')

@admin.register(Distributor)
class DistributorAdmin(admin.ModelAdmin):
    list_display = ('name', 'url')

@admin.register(GameLog)
class GameLogAdmin(admin.ModelAdmin):
    pass

