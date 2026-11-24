from django.contrib import admin
from .models import Game, Distributor, GameLog, Platform


@admin.register(Game)
class GameAdmin(admin.ModelAdmin):
    list_display = ('name', 'url_igdb')
    prepopulated_fields = {"slug": ["name"]}

@admin.register(Platform)
class DistributorAdmin(admin.ModelAdmin):
    list_display = ('name', 'family', 'type')
    prepopulated_fields = {"slug": ["name"]}

@admin.register(Distributor)
class DistributorAdmin(admin.ModelAdmin):
    list_display = ('name', 'url')
    prepopulated_fields = {"slug": ["name"]}

@admin.register(GameLog)
class GameLogAdmin(admin.ModelAdmin):
    pass

