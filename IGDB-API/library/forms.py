from django import forms
from django.forms import ModelForm
from django.utils.translation import gettext_lazy as _
from .models import GameLog


class GameLogForm(ModelForm):
    platform = forms.CharField(
        widget=forms.TextInput(attrs={
            'list': "platforms",
            'placeholder': "e.g., Steam, Epic Games, PS5",
            'size': "30"
        }))
    distributor = forms.CharField(
        required=False,
        label="Where",
        widget=forms.TextInput(attrs={
            'list': "distributors",
            'placeholder': "e.g., G2A, Microsoft Store, GOG",
            'size': "30"
        }))

    field_order = ['platform', 'distributor', "got_from", "on_date", "avail_until", "note"]

    class Meta:
        model = GameLog
        fields = ["got_from", "on_date", "avail_until", "note"]
        labels = {
            # "distributor": _("Where"),
            "got_from": _("How"),
            "on_date": _("When"),
            "avail_until": _("Available until"),
            "note": _("Limitation or other notes"),
        }
        widgets = {
            "on_date": forms.DateInput(attrs={'type': 'date'}),
            # "platform": ,
            # "distributor": ,
            'got_from': forms.TextInput(attrs={
                'list': "methods"
            }),
            'avail_until': forms.Textarea(attrs={
                "cols": 32, "rows": 5
            }),
            'note': forms.Textarea(attrs={
                "cols": 32, "rows": 5
            })
        }
        # help_texts = {
        # }
        # error_messages = {
        #     "name": {
        #         "max_length": _("This writer's name is too long."),
        #     },
        # }

# gamelog = GameLog(game_id=game_id)
# form = GameLogForm(request.POST, instance=gamelog)
# form.save()