import datetime
from django import template

register = template.Library()

@register.filter
def fromtimestamp(value):
    if value:
        return datetime.datetime.fromtimestamp(value)
    else:
        return value
