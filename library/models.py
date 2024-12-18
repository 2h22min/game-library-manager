from django.db import models
from django.db.models import UniqueConstraint
from django.urls import reverse


class Distributor(models.Model):
    name = models.CharField(max_length=32)
    url = models.CharField(max_length=128, blank=True, null=True)
    note = models.TextField(blank=True, null=True)  # This field type is a guess.

    class Meta:
        db_table = 'distributor'
        constraints = [
            UniqueConstraint(
                fields=['name'],
                name='uk_dist_name',
                violation_error_message = "Distributor already exists"
            ),
        ]

    def get_absolute_url(self):
        return reverse("distributor-detail", args=[str(self.name)])

    def __str__(self):
        return self.name


class GameLog(models.Model):
    game_id = models.IntegerField()
    distributor = models.ForeignKey('Distributor', models.DO_NOTHING, db_column='distributor')
    got_from = models.CharField(max_length=64)
    on_date = models.DateField()
    avail_until = models.CharField(max_length=64, blank=True, null=True)
    limitation = models.TextField(blank=True, null=True)  # This field type is a guess.

    class Meta:
        db_table = 'game_log'
        constraints = [
            UniqueConstraint(
                fields=['game_id', 'distributor'],
                name='uk_game_dist',
                violation_error_message = "Same game and distributor already registered"
            ),
        ]

    def get_absolute_url(self):
        return reverse("game-detail", args=[str(self.id)])

    def __str__(self):
        return f'Game {self.game_id} distributed by {self.distributor}' 
