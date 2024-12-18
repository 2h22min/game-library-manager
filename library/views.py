from django.shortcuts import render
from .models import GameLog, Distributor
from django.views import generic


def index(request):
    """View function for home library page."""

    # Generate counts of some of the main objects
    num_gamelogs = GameLog.objects.count()
    num_dists = Distributor.objects.count()

    # Available books (status = 'a')
    num_steamgames = GameLog.objects.filter(distributor__exact=1).count()

    context = {
        'num_gamelogs': num_gamelogs,
        'num_dists': num_dists,
        'num_steamgames': num_steamgames,
    }

    # Render the HTML template index.html with the data in the context variable
    return render(request, 'index.html', context=context)

class GameListView(generic.ListView):
    model = GameLog
    context_object_name = 'game_list'   # name for the list as a template variable
    template_name = 'games/list.html'  # template name/location
    paginate_by = 10
    
    def get_context_data(self, **kwargs):
        context = super(GameListView, self).get_context_data(**kwargs)

        # Add data to context
        context['addit_data'] = 'Additional context var'
        return context
    
class GameDetailView(generic.DetailView):
    model = GameLog
