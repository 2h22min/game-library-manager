from datetime import date
from django.db import models
from django.db.models import UniqueConstraint
from django.urls import reverse


class Game(models.Model):
    name = models.CharField(max_length=64)
    slug = models.SlugField()
    type = models.CharField(max_length=32)

    # Involved companies
    developer = models.CharField(max_length=32, blank=True)
    publisher = models.CharField(max_length=32, blank=True)
    porting = models.CharField(max_length=32, blank=True)

    cover_url = models.CharField(max_length=255, blank=True)
    url_igdb = models.CharField(max_length=255, blank=True)

    class Meta:
        db_table = 'game'

    def __str__(self):
        return self.name


class Platform(models.Model):
    name = models.CharField(unique=True, max_length=32)
    family = models.CharField(max_length=32, blank=True)
    type = models.CharField(max_length=32, blank=True)
    note = models.TextField(blank=True)
    slug = models.SlugField(blank=True)

    class Meta:
        db_table = 'platform'

    def get_absolute_url(self):
        return reverse("platform-detail", args=[str(self.name)])

    def __str__(self):
        return self.name


class Distributor(models.Model):
    name = models.CharField(unique=True, max_length=32)
    url = models.CharField(max_length=128, blank=True)
    note = models.TextField(blank=True)
    slug = models.SlugField(blank=True)

    class Meta:
        db_table = 'distributor'

    def get_absolute_url(self):
        return reverse("distributor-detail", args=[str(self.name)])

    def __str__(self):
        return self.name


class GameLog(models.Model):
    game_id = models.ForeignKey(Game, models.PROTECT, db_column='game_id')
    platform = models.ForeignKey(Platform, models.PROTECT, db_column='platform',
                                 help_text="Where is it playable on?")
    
    # Optional extras about its acquisition
    distributor = models.ForeignKey(Distributor, models.PROTECT, db_column='distributor', null=True)
    got_from = models.CharField(max_length=128, blank=True)
    on_date = models.DateField(default=date.today)
    avail_until = models.CharField(max_length=128, blank=True)
    note = models.TextField(blank=True)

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

# TODO: gametags:
# game_modes, genres, tags, themes, keywords, etc.