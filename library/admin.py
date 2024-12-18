from django.contrib import admin
from .models import GameLog, Distributor


@admin.register(Distributor)
class DistributorAdmin(admin.ModelAdmin):
    list_display = ('name', 'url')

@admin.register(GameLog)
class GameLogAdmin(admin.ModelAdmin):
    pass

