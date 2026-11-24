from django.urls import path
from . import views


urlpatterns = [
    path('', views.index, name='index'),
    path('games/', views.GameListView.as_view(), name='games'),
    path('game/<int:pk>', views.GameDetailView.as_view(), name='game-detail'),
    path('games/partsearch/', views.partial_search, name='partial-search'),
    path('games/add/', views.add_game, name='partial-search-game'),
    path('games/add/<str:igdb_id>', views.add_game, name='add-game'),
]