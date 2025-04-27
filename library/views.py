from django.shortcuts import render
from .models import GameLog, Distributor
from django.views import generic
from gamelibrary_manager.utils import api_fetch_json


async def index(request):
    """View function for home library page."""

    # Generate counts of some of the main objects
    num_gamelogs = await GameLog.objects.acount()
    num_dists = await Distributor.objects.acount()

    num_steamgames = await GameLog.objects.filter(distributor__exact=1).acount()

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
    template_name = 'games/list.html'
    paginate_by = 10
    
    # async def get_context_data(self, **kwargs):
    #     context = super(GameListView, self).get_context_data(**kwargs)

    #     # Add data to context
    #     context['addit_data'] = 'Additional context var'
    #     return context
    
class GameDetailView(generic.DetailView):
    model = GameLog


async def partial_search(request):
    if request.htmx:
        search = request.GET.get('q')
        page_num = int(request.GET.get('page', 1))
        
        results = []
        more_loadable = False

        if search:
            q = ('f name, cover.url, first_release_date, summary, '
                 'genres.name, keywords.name, themes.name; '
                 f'w name ~ *"{search}"*; '
                 'sort total_rating desc;'
                 f'limit 5; offset {(page_num-1)*4};')
            results = await api_fetch_json(q)
            
            if len(results) > 4:
                more_loadable = results.pop()
            
        return render(
            request=request,
            template_name='partial_results.html',
            context={
                'page': page_num+1,
                'results': results,
                'more_loadable': more_loadable
            }
        )
    return render(request, 'partial_search.html')
