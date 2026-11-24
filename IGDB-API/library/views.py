from asgiref.sync import sync_to_async
from django.shortcuts import redirect, render
from django.views import generic

from gamelibrary_manager.utils import api_fetch_json
from .forms import GameLogForm
from .models import Game, GameLog, Distributor, Platform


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

async def add_game(request, igdb_id = None):
    if request.method == "POST":
        form = GameLogForm(request.POST)
        if form.is_valid():
            gamelog = form.save(commit=False)

            # Save game if it doesn't match existing record
            game, created = await Game.objects.aget_or_create(
                id=igdb_id)
            if created:
                q = ('f name, slug, game_type.type, involved_companies.developer,'
                    'involved_companies.publisher, involved_companies.porting,'
                    'involved_companies.company.name, cover.url, url; '
                    f'w id = {igdb_id}; ')
                results = await api_fetch_json(q)
                try:
                    game_data = results[0]

                    for company in game_data["involved_companies"]:
                        for role in (role for role, value in
                            company.items() if value is True):
                            if list(vars(game).values()
                                    ).count(vars(game)[role]) == 1:
                                # Set company in role if present value is not
                                # unique (within the involved companies)
                                continue
                            vars(game)[role] = company["company"]["name"]

                    game.name = game_data["name"]
                    game.slug = game_data["slug"]
                    game.type = game_data["game_type"]["type"]
                    game.cover_url = game_data["cover"]["url"]
                    game.url_igdb = game_data["url"]

                    await game.asave()

                except (IndexError, ):
                    # TODO
                    raise

            gamelog.game_id = game

            # Save platform if it doesn't match existing record
            platform_name = form.cleaned_data['platform'].strip()
            platform, created = await Platform.objects.aget_or_create(
                name__iexact=platform_name, defaults={'name': platform_name})
            gamelog.platform = platform

            if form.data['distributor']:
                # Save distributor if it doesn't match existing record
                distributor_name = form.cleaned_data['distributor'].strip()
                distributor, created = await Distributor.objects.aget_or_create(
                    name__iexact=distributor_name, defaults={'name': distributor_name})
                gamelog.distributor = distributor

            await gamelog.asave()
            return redirect('/')

    # if a GET (or any other method) create a blank form
    else:
        form = GameLogForm()

    results = await api_fetch_json(f'f cover.url; w id = {igdb_id}; ')
    try:
        game_cover_big = results[0]["cover"]["url"]
        game_cover_big = game_cover_big.split("/")
        game_cover_big[-2] = "t_720p"
        game_cover_big = "/".join(game_cover_big)
    except:
        raise # TODO

    return render(request, "add_gamelog.html", {
        "form": form,
        "platforms": [platf async for platf in Platform.objects.all()],
        "distributors": [distr async for distr in Distributor.objects.all()],
        "game_cover": game_cover_big
    })
