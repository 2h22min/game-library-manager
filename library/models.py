from django.db import models
from django.db.models import UniqueConstraint
from django.urls import reverse


class Game(models.Model):
    name = models.CharField(max_length=64)
    slug = models.CharField(max_length=64)
    category = models.CharField(max_length=20, blank=True, null=True)
    developer = models.CharField(max_length=32, blank=True, null=True)
    publisher = models.CharField(max_length=32, blank=True, null=True)
    porting = models.CharField(max_length=32, blank=True, null=True)
    cover_url = models.CharField(max_length=255, blank=True, null=True)
    url_igdb = models.CharField(max_length=255, blank=True, null=True)

    class Meta:
        db_table = 'game'

    def __str__(self):
        return self.name


class Distributor(models.Model):
    name = models.CharField(unique=True, max_length=32)
    url = models.CharField(max_length=128, blank=True, null=True)
    note = models.TextField(blank=True, null=True)
    slug = models.CharField(max_length=32, blank=True, null=True)

    class Meta:
        db_table = 'distributor'

    def get_absolute_url(self):
        return reverse("distributor-detail", args=[str(self.name)])

    def __str__(self):
        return self.name


class GameLog(models.Model):
    game_id = models.ForeignKey(Game, models.PROTECT, db_column='game_id')
    distributor = models.ForeignKey(Distributor, models.PROTECT, db_column='distributor')
    got_from = models.CharField(max_length=128)
    on_date = models.DateField()
    avail_until = models.CharField(max_length=128, blank=True, null=True)
    limitation = models.TextField(blank=True, null=True)
    url = models.CharField(max_length=255, blank=True, null=True)

    class Meta:
        db_table = 'game_log'
        constraints = [
            UniqueConstraint(
                fields=['game_id', 'distributor'],
                name='uk_game_dist',
                violation_error_message = "Same game and distributor already registered."
            ),
        ]

    def get_absolute_url(self):
        return reverse("game-detail", args=[str(self.id)])

    def __str__(self):
        return f'Game {self.game_id} distributed by {self.distributor}' 
